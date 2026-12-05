param(
    [ValidateSet("fast", "full", "gate")][string]$Mode = "fast"
)

$ErrorActionPreference = "Stop"
$root = (git rev-parse --show-toplevel)
Set-Location $root

$script:failed = New-Object System.Collections.Generic.List[string]
$script:skipped = New-Object System.Collections.Generic.List[string]

function Invoke-Step([string]$name, [scriptblock]$body) {
    Write-Host "==> $name"
    $global:LASTEXITCODE = 0
    try {
        & $body
        if ($LASTEXITCODE -ne 0) { $script:failed.Add($name) }
    } catch {
        Write-Host $_
        $script:failed.Add($name)
    }
}

function Skip-Step([string]$name, [string]$reason) {
    Write-Host "==> $name (skipped: $reason)"
    $script:skipped.Add("${name}: $reason")
}

function Test-Tool([string]$name) {
    return $null -ne (Get-Command $name -ErrorAction SilentlyContinue)
}

function Get-BaseRef {
    $candidates = @()
    if ($env:GITHUB_BASE_REF) { $candidates += "origin/$($env:GITHUB_BASE_REF)" }
    $candidates += @("origin/main", "main")
    foreach ($ref in $candidates) {
        git rev-parse --verify --quiet $ref | Out-Null
        if ($LASTEXITCODE -eq 0) { return (git merge-base HEAD $ref) }
    }
    return (git rev-list --max-parents=0 HEAD | Select-Object -First 1)
}

function Get-XmakeTargets {
    $lua = Get-Content -Raw (Join-Path $root "xmake.lua")
    return @([regex]::Matches($lua, 'target\("([^"]+)"') | ForEach-Object { $_.Groups[1].Value })
}

$base = Get-BaseRef
$global:LASTEXITCODE = 0
Write-Host "ci: mode $Mode, base $($base.Substring(0, 10))"

Invoke-Step "policy (comments, size, secrets)" {
    & powershell.exe -NoProfile -ExecutionPolicy Bypass -File (Join-Path $root "scripts/hooks/pre-commit.ps1") -Base $base
}

Invoke-Step "commit messages" {
    $bad = 0
    foreach ($sha in (git rev-list --no-merges "$base..HEAD")) {
        $tmp = [IO.Path]::GetTempFileName()
        try {
            [IO.File]::WriteAllText($tmp, ((git log -1 --format=%B $sha) -join "`n"), (New-Object Text.UTF8Encoding($false)))
            & powershell.exe -NoProfile -ExecutionPolicy Bypass -File (Join-Path $root "scripts/hooks/commit-msg.ps1") $tmp
            if ($LASTEXITCODE -ne 0) { Write-Host "  in commit $($sha.Substring(0, 10))"; $bad++ }
        } finally {
            Remove-Item -LiteralPath $tmp -Force
        }
    }
    $global:LASTEXITCODE = [int]($bad -gt 0)
}

$newSources = @(git diff --name-only --diff-filter=A $base | Where-Object { $_ -match '\.(cpp|h|hpp)$' -and $_ -notmatch '^third_party/' })
$newSources += @(git ls-files --others --exclude-standard | Where-Object { $_ -match '\.(cpp|h|hpp)$' })
if ($newSources.Count -eq 0) {
    Skip-Step "format" "no new C++ files"
} elseif (Test-Tool "clang-format") {
    Invoke-Step "format (new C++ files)" { clang-format --dry-run --Werror @newSources }
} else {
    Skip-Step "format" "clang-format missing (winget install LLVM.LLVM)"
}

$targets = Get-XmakeTargets
$testTargets = @($targets | Where-Object { $_ -like "*_tests" })
$buildTargets = if ($Mode -eq "fast") { @("server") } else { @("server", "client", "proxy", "launcher") }

if (Test-Tool "xmake") {
    Invoke-Step "configure (x86 release)" { xmake f -y -p windows -a x86 -m release }
    foreach ($target in ($buildTargets + $testTargets)) {
        Invoke-Step "build $target" { xmake build -y $target }
    }
    foreach ($target in $testTargets) {
        Invoke-Step "test $target" { xmake run $target }
    }
} else {
    Skip-Step "build and tests" "xmake missing (winget install xmake-io.xmake); the Quality workflow builds them"
}

$desktop = Join-Path $root "desktop"
$desktopTouched = @(git diff --name-only $base -- desktop shared/config.h).Count + @(git ls-files --others --exclude-standard desktop).Count
if ($Mode -eq "fast" -and $desktopTouched -eq 0) {
    Skip-Step "launcher" "no launcher changes"
} elseif (-not (Test-Tool "npm")) {
    Skip-Step "launcher" "Node.js missing (winget install OpenJS.NodeJS.LTS)"
} else {
    Push-Location $desktop
    try {
        if ($env:CI -or -not (Test-Path "node_modules")) {
            Invoke-Step "launcher: npm ci" { npm ci --no-audit --no-fund }
        }
        Invoke-Step "launcher: svelte-check" { npm run check }
        Invoke-Step "launcher: vite build" { npm run build }
        if (-not (Test-Tool "cargo")) {
            Skip-Step "launcher: rust" "Rust missing (winget install Rustlang.Rustup)"
        } else {
            Invoke-Step "launcher: cargo fmt" { cargo fmt --manifest-path src-tauri/Cargo.toml --check }
            if ($Mode -eq "fast") {
                Skip-Step "launcher: clippy, tests, build" "full mode only; the Quality workflow runs them"
            } else {
                Invoke-Step "launcher: clippy" { cargo clippy --manifest-path src-tauri/Cargo.toml --locked --all-targets -- -D warnings }
                Invoke-Step "launcher: cargo test" { cargo test --manifest-path src-tauri/Cargo.toml --locked }
                Invoke-Step "launcher: release build" { npm run tauri -- build --no-bundle }
            }
        }
    } finally {
        Pop-Location
    }
}

if ($Mode -eq "gate") {
    $changed = @(git diff --name-only --diff-filter=ACMR $base | Where-Object { $_ -match '\.(cpp|h)$' -and $_ -notmatch '^third_party/' })
    if ($changed.Count -eq 0) {
        Skip-Step "cppcheck" "no changed C++ files"
    } elseif (Test-Tool "cppcheck") {
        Invoke-Step "cppcheck (changed files)" {
            cppcheck --quiet --error-exitcode=1 --std=c++17 --language=c++ --inline-suppr --enable=warning,performance,portability --suppress=missingIncludeSystem -I shared -I third_party @changed
        }
    } else {
        Skip-Step "cppcheck" "cppcheck missing (winget install Cppcheck.Cppcheck)"
    }
}

Write-Host ""
foreach ($s in $script:skipped) { Write-Host "skipped: $s" }
if ($script:failed.Count -gt 0) {
    foreach ($f in $script:failed) { [Console]::Error.WriteLine("failed: $f") }
    [Console]::Error.WriteLine("ci: RED")
    exit 1
}
Write-Host "ci: GREEN"
exit 0
