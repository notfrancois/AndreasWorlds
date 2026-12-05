$ErrorActionPreference = "SilentlyContinue"

$raw = [Console]::In.ReadToEnd()
$match = [regex]::Match($raw, '"file_path"\s*:\s*"((?:\\.|[^"\\])*)"')
if (-not $match.Success) { exit 0 }
$path = $match.Groups[1].Value -replace '\\\\', '/' -replace '\\', '/'

$notes = New-Object System.Collections.Generic.List[string]
if ($path -match '\.(cpp|h|hpp|ps1|lua|ya?ml)$') {
    $notes.Add("no comments in code; the PR body carries the why")
}
if ($path -match '/client/src/') {
    $notes.Add("client runs inside gta_sa.exe 1.0 US: every address comes from plugin-sdk or gta-reversed and is cited in the PR; game state is touched on the game thread only")
}
if ($path -match '/shared/network/') {
    $notes.Add("packet IDs are append-only before PACKET_ID_MAX with a matching ePacketType_ToString entry; PlayerConnected and PlayerDisconnected layouts never change")
}
if ($path -match '/server/src/') {
    $notes.Add("every handler checks its sender (host-only actions check m_bIsHost) and bounds every size read from the wire")
}
if ($path -match '/scm/') {
    $notes.Add("scm sources compile with Sanny Builder 4 plus sdk/ opcodes; main.scm and script.img are build outputs")
}
if ($path -match '\.ps1$') {
    $notes.Add("Windows PowerShell 5.1: no &&, ||, ?:, ?? or ?.")
}
if ($notes.Count -gt 0) { Write-Host ("reminder: " + ($notes -join "; ")) }
exit 0
