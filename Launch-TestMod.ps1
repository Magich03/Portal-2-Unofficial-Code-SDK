param([string]$Map)
$ErrorActionPreference = 'Stop'
$gameRoot = 'D:\SteamLibrary\steamapps\common\Portal 2'
$modRoot = Join-Path $PSScriptRoot 'game\portal2_native'
foreach ($name in @('client','server')) {
    $buildRecord = Join-Path $PSScriptRoot "build\$name-build.json"
    if (-not (Test-Path -LiteralPath $buildRecord)) {
        throw "No successful native $name.dll build is recorded. The port is unfinished; see README_NATIVE.md."
    }
    $record = Get-Content -LiteralPath $buildRecord -Raw | ConvertFrom-Json
    $dll = Join-Path $modRoot "bin\$name.dll"
    if (-not (Test-Path -LiteralPath $dll)) { throw "Testing mod is missing its own $name.dll" }
    $expected = $record.sha256
    if (-not $expected -or (Get-FileHash -LiteralPath $dll -Algorithm SHA256).Hash.ToLowerInvariant() -ne $expected) {
        throw "Testing mod $name.dll does not match the recorded build."
    }
}
$workspaceState = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'native-workspace.json') -Raw | ConvertFrom-Json
if (-not $workspaceState.port_complete) {
    throw 'The DLLs are built, but the native engine-interface port is incomplete. Launch is disabled until those known ABI mismatches are resolved; see README_NATIVE.md.'
}
# No copying, patching, or replacement of installed-game DLLs occurs here.
$arguments = @('-game',('"' + $modRoot + '"'),'-insecure','-dev','-console','-novid','-windowed','-noborder','-w','1280','-h','720')
if ($Map) {
    if ($Map -notmatch '^[A-Za-z0-9_/-]+$') { throw 'Map name contains unsupported characters.' }
    $arguments += @('+map',$Map)
}
Start-Process -FilePath (Join-Path $gameRoot 'portal2.exe') -WorkingDirectory $gameRoot -ArgumentList $arguments
