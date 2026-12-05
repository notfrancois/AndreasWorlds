param(
    [Parameter(Mandatory = $true)][string]$MessageFile
)

$ErrorActionPreference = "Stop"

$MaxSubject = 72
$Types = '^(feat|fix|chore|docs|test|refactor|ci|perf|build)(\([\w,-]+\))?!?: \S.*$'
$Ascii = '^[\x20-\x7E]*$'
$AiTrail = '(?im)^co-authored-by:|generated with|noreply@anthropic\.com|claude-session:'
$GitGenerated = '^(Merge |Revert "|(fixup|squash|amend)! )'

$raw = [IO.File]::ReadAllText((Resolve-Path -LiteralPath $MessageFile), [Text.Encoding]::UTF8)
$raw = ($raw -split '(?m)^# -+ >8 -+\r?$')[0]
$lines = @($raw -split "\r?\n" | Where-Object { -not $_.StartsWith("#") })
$message = ($lines -join "`n").Trim()
$subject = if ($lines.Count -gt 0) { $lines[0].TrimEnd() } else { "" }

if ($subject -match $GitGenerated) { exit 0 }

$errors = New-Object System.Collections.Generic.List[string]
if ($subject -cnotmatch $Types) {
    $errors.Add("subject must be 'type(scope): subject' with type feat|fix|chore|docs|test|refactor|ci|perf|build")
}
if ($subject.Length -gt $MaxSubject) {
    $errors.Add("subject must be at most $MaxSubject characters, it has $($subject.Length)")
}
if ($subject -notmatch $Ascii) {
    $errors.Add("subject must be plain ASCII English")
}
if ($lines.Count -gt 1 -and $lines[1].Trim().Length -gt 0) {
    $errors.Add("leave a blank line between the subject and the body")
}
if ($message -match $AiTrail) {
    $errors.Add("remove the AI trail (Co-Authored-By, Generated with, session links)")
}

if ($errors.Count -gt 0) {
    foreach ($e in $errors) { [Console]::Error.WriteLine("commit-msg: $e") }
    exit 1
}
exit 0
