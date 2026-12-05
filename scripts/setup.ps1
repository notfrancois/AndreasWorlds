$ErrorActionPreference = "Stop"
$root = (git rev-parse --show-toplevel)
Set-Location $root

git config core.hooksPath .githooks
Write-Host "git hooks: .githooks (commit-msg, pre-commit)"

$remotes = @(git remote)
if ($remotes -notcontains "upstream") {
    git remote add upstream https://github.com/Tornamic/CoopAndreas.git
    git remote set-url --push upstream DISABLED
    Write-Host "remote upstream: Tornamic/CoopAndreas (push disabled)"
}

$tools = [ordered]@{
    "xmake"        = "winget install xmake-io.xmake"
    "clang-format" = "winget install LLVM.LLVM"
    "cppcheck"     = "winget install Cppcheck.Cppcheck"
    "gh"           = "winget install GitHub.cli"
    "npm"          = "winget install OpenJS.NodeJS.LTS"
    "cargo"        = "winget install Rustlang.Rustup"
}
foreach ($name in $tools.Keys) {
    if (Get-Command $name -ErrorAction SilentlyContinue) {
        Write-Host "ok      $name"
    } else {
        Write-Host "missing $name -> $($tools[$name])"
    }
}

$vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
$msvc = $null
if (Test-Path $vswhere) {
    $msvc = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
}
if ($msvc) {
    Write-Host "ok      MSVC ($msvc)"
} else {
    Write-Host "missing MSVC -> winget install Microsoft.VisualStudio.2022.BuildTools --override `"--add Microsoft.VisualStudio.Workload.VCTools --includeRecommended --passive`""
}

if ($env:GTA_SA_DIR -and (Test-Path (Join-Path $env:GTA_SA_DIR "gta_sa.exe"))) {
    Write-Host "ok      GTA_SA_DIR ($env:GTA_SA_DIR)"
} else {
    Write-Host "missing GTA_SA_DIR -> [Environment]::SetEnvironmentVariable('GTA_SA_DIR', 'C:\Games\GTA San Andreas', 'User')"
}
