$ErrorActionPreference = "SilentlyContinue"

$root = if ($env:CLAUDE_PROJECT_DIR) { $env:CLAUDE_PROJECT_DIR } else { (git rev-parse --show-toplevel) }
Set-Location $root

function Get-State([bool]$ok) { if ($ok) { "up" } else { "missing" } }

$xmake = Get-State ($null -ne (Get-Command xmake))
$format = Get-State ($null -ne (Get-Command clang-format))
$vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
$msvcPath = if (Test-Path $vswhere) { & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath } else { $null }
$msvc = Get-State ([bool]$msvcPath)
$game = Get-State ([bool]($env:GTA_SA_DIR -and (Test-Path (Join-Path $env:GTA_SA_DIR "gta_sa.exe"))))
$hooks = git config core.hooksPath
$behind = git rev-list --count "HEAD..upstream/main"

Write-Host "toolchain: xmake=$xmake msvc=$msvc clang-format=$format gta_sa=$game githooks=$(if ($hooks -eq '.githooks') { 'on' } else { 'off' }) upstream-behind=$behind"
if ($xmake -eq "missing" -or $msvc -eq "missing") {
    Write-Host "no local build: scripts/ci.ps1 skips build and tests; the Quality workflow on GitHub is the build verdict"
}
if ($hooks -ne ".githooks") {
    Write-Host "git hooks are off: run powershell -File scripts/setup.ps1"
}
exit 0
