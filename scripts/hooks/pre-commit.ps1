param(
    [string]$Base = "",
    [switch]$All
)

$ErrorActionPreference = "Stop"
Set-Location (git rev-parse --show-toplevel)

$MaxTokens = 5000
$BytesPerToken = 4
$Exempt = '^(third_party/|sdk/|scm/main\.scm$|scm/script\.img$|.*\.(png|ico|icns|aps|img|scm|dll|exe|lib|woff2?|ttf)$|(.*/)?(package-lock\.json|Cargo\.lock)$)'
$Secrets = [ordered]@{
    "private key"   = '-----BEGIN (RSA |EC |OPENSSH )?PRIVATE KEY-----'
    "Anthropic key" = '\bsk-ant-[A-Za-z0-9_-]{20,}'
    "GitHub token"  = '\b(gh[pousr]_[A-Za-z0-9]{36}|github_pat_[A-Za-z0-9_]{60,})\b'
    "AWS key"       = '\bAKIA[0-9A-Z]{16}\b'
    "Discord token" = '\b[MN][A-Za-z\d]{23,25}\.[\w-]{6}\.[\w-]{27,38}\b'
}

function Remove-StringLiterals([string]$line) {
    $line = [regex]::Replace($line, 'R"([^(\s]*)\((.*?)\)\1"', '""')
    $line = [regex]::Replace($line, '"(\\.|[^"\\])*"', '""')
    $line = [regex]::Replace($line, '`(\\.|[^`\\])*`', '``')
    return [regex]::Replace($line, "'(\\.|[^'\\])*'", "''")
}

function Test-Comment([string]$path, [string]$line) {
    $trimmed = $line.Trim()
    if ($path -match '\.(c|cc|cpp|cxx|h|hh|hpp|inl)$') {
        $code = Remove-StringLiterals $line
        return ($code -match '//' -or $code -match '/\*' -or $trimmed -match '^\*/' )
    }
    if ($path -match '\.(html|svelte)$' -and $line.Contains("<!--")) {
        return $true
    }
    if ($path -match '\.(rs|ts|tsx|js|mjs|cjs|svelte|css|html|json)$') {
        if ($path.EndsWith(".rs")) {
            $line = [regex]::Replace($line, "'(?>[A-Za-z_]\w*)(?!')", "")
        }
        $code = Remove-StringLiterals $line
        return ($code -match '(?<![:\\])//' -or $code -match '/\*' -or $trimmed -match '^\*/')
    }
    if ($path -match '\.(ps1|psm1|psd1)$') {
        $code = Remove-StringLiterals $line
        return (($trimmed.StartsWith("#") -and -not $trimmed.StartsWith("#Requires")) -or $code.Contains("<#"))
    }
    if ($path -match '\.(ya?ml|sh|ini|toml)$' -or $path -match '^\.githooks/') {
        return ($trimmed.StartsWith("#") -and -not $trimmed.StartsWith("#!"))
    }
    if ($path -match '\.lua$') {
        return $trimmed.StartsWith("--")
    }
    return $false
}

function Get-Changes {
    $changes = @{}
    if ($All) {
        foreach ($path in (git ls-files)) { $changes[$path] = "A" }
        return $changes
    }
    $statusArgs = if ($Base) { @("diff", "--name-status", "--diff-filter=ACMR", $Base) } else { @("diff", "--cached", "--name-status", "--diff-filter=ACMR") }
    foreach ($row in (& git @statusArgs)) {
        $parts = $row -split "`t"
        $changes[$parts[-1]] = $parts[0].Substring(0, 1)
    }
    if ($Base) {
        foreach ($path in (git ls-files --others --exclude-standard)) { $changes[$path] = "A" }
    }
    return $changes
}

function Get-AddedLines($changes) {
    $added = New-Object System.Collections.Generic.List[object]
    $newFiles = @($changes.Keys | Where-Object { $changes[$_] -eq "A" })
    foreach ($path in $newFiles) {
        if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { continue }
        $number = 0
        $lines = @()
        try { $lines = [IO.File]::ReadAllLines((Resolve-Path -LiteralPath $path), [Text.Encoding]::UTF8) } catch { continue }
        foreach ($line in $lines) {
            $number++
            $added.Add([pscustomobject]@{ Path = $path; Number = $number; Text = $line })
        }
    }
    $modified = @($changes.Keys | Where-Object { $changes[$_] -ne "A" })
    if ($modified.Count -eq 0) { return $added }
    $diffArgs = if ($Base) { @("diff", "-U0", "--no-color", $Base, "--") } else { @("diff", "--cached", "-U0", "--no-color", "--") }
    $file = $null
    $number = 0
    foreach ($line in (& git @($diffArgs + $modified))) {
        if ($line.StartsWith("+++ ")) { $file = $line.Substring(6); continue }
        if ($line -match '^@@ -\S+ \+(\d+)') { $number = [int]$Matches[1]; continue }
        if ($line.StartsWith("+") -and $file) {
            $added.Add([pscustomobject]@{ Path = $file; Number = $number; Text = $line.Substring(1) })
            $number++
        }
    }
    return $added
}

function Get-Content-Bytes([string]$path, [string]$revision) {
    if ($revision -eq "WORKTREE") {
        if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { return [byte[]]@() }
        return [IO.File]::ReadAllBytes((Resolve-Path -LiteralPath $path))
    }
    $tmp = [IO.Path]::GetTempFileName()
    try {
        cmd /c "git show `"$($revision):$path`" > `"$tmp`" 2>nul" | Out-Null
        return [IO.File]::ReadAllBytes($tmp)
    } finally {
        Remove-Item -LiteralPath $tmp -Force
    }
}

$errors = New-Object System.Collections.Generic.List[string]
$warnings = New-Object System.Collections.Generic.List[string]
$changes = Get-Changes
$checked = @($changes.Keys | Where-Object { $_ -notmatch $Exempt } | Sort-Object)
$scoped = @{}
foreach ($path in $checked) { $scoped[$path] = $changes[$path] }

foreach ($entry in (Get-AddedLines $scoped)) {
    if (Test-Comment $entry.Path $entry.Text) {
        $preview = $entry.Text.Trim()
        if ($preview.Length -gt 50) { $preview = $preview.Substring(0, 50) + "..." }
        $errors.Add("$($entry.Path):$($entry.Number): comments are not allowed: $preview")
    }
}

$current = if ($Base -or $All) { "WORKTREE" } else { "" }
$previous = if ($Base) { $Base } else { "HEAD" }
foreach ($path in $checked) {
    $bytes = if ($current -eq "WORKTREE") { Get-Content-Bytes $path "WORKTREE" } else { Get-Content-Bytes $path "" }
    if ($bytes.Length -eq 0) { continue }
    $probe = [Math]::Min($bytes.Length, 8000)
    if ([Array]::IndexOf($bytes, [byte]0, 0, $probe) -ge 0) { continue }
    $text = [Text.Encoding]::UTF8.GetString($bytes)
    foreach ($name in $Secrets.Keys) {
        if ($text -match $Secrets[$name]) { $errors.Add("${path}: looks like a $name; keep it out of git") }
    }
    $tokens = [int]($bytes.Length / $BytesPerToken)
    if ($tokens -le $MaxTokens) { continue }
    $before = if ($All -or $changes[$path] -eq "A") { 0 } else { [int]((Get-Content-Bytes $path $previous).Length / $BytesPerToken) }
    if ($before -gt $MaxTokens) {
        $warnings.Add("${path}: ~$tokens tokens, inherited over $MaxTokens; do not grow it further")
    } else {
        $errors.Add("${path}: ~$tokens tokens, max $MaxTokens; split it")
    }
}

foreach ($warning in $warnings) { Write-Host "pre-commit: warning: $warning" }
if ($errors.Count -gt 0) {
    foreach ($e in $errors) { [Console]::Error.WriteLine("pre-commit: $e") }
    exit 1
}
exit 0
