$ErrorActionPreference = "Continue"

$raw = [Console]::In.ReadToEnd()
if ($raw -match '"stop_hook_active"\s*:\s*true') { exit 0 }

$root = if ($env:CLAUDE_PROJECT_DIR) { $env:CLAUDE_PROJECT_DIR } else { (git rev-parse --show-toplevel) }
Set-Location $root

git diff --quiet
$unstaged = $LASTEXITCODE
git diff --cached --quiet
$staged = $LASTEXITCODE
$untracked = @(git ls-files --others --exclude-standard)
if ($unstaged -eq 0 -and $staged -eq 0 -and $untracked.Count -eq 0) { exit 0 }

New-Item -ItemType Directory -Force (Join-Path $root "tmp") | Out-Null
$log = Join-Path $root "tmp/guard.log"
cmd /c "powershell.exe -NoProfile -ExecutionPolicy Bypass -File `"$root\scripts\ci.ps1`" fast > `"$log`" 2>&1"
if ($LASTEXITCODE -ne 0) {
    [Console]::Error.WriteLine("Guard is red: scripts/ci.ps1 fast failed. Last lines:")
    Get-Content $log -Tail 30 | ForEach-Object { [Console]::Error.WriteLine($_) }
    [Console]::Error.WriteLine("Full log in tmp/guard.log")
    exit 2
}
exit 0
