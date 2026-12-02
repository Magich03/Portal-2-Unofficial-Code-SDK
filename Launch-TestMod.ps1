param(
    [string]$Map,
    [ValidateSet('Release', 'RelWithDebInfo')][string]$Configuration = 'Release',
    [string]$BuildDirectory
)
$ErrorActionPreference = 'Stop'
if (Get-Process portal2 -ErrorAction SilentlyContinue) { throw 'Close the running Portal 2 instance before launching another.' }
if (-not $BuildDirectory) {
    $candidates = @('build\vs2026', 'build\vs2022', 'build\cmake\windows-x86') |
        ForEach-Object { Join-Path $PSScriptRoot $_ } |
        Where-Object { Test-Path (Join-Path $_ 'CMakeCache.txt') } |
        Sort-Object { (Get-Item (Join-Path $_ 'CMakeCache.txt')).LastWriteTimeUtc } -Descending
    $BuildDirectory = $candidates | Select-Object -First 1
}
if (-not $BuildDirectory) { throw 'Generate and build the SDK solution first.' }
$cache = Get-Content -LiteralPath (Join-Path $BuildDirectory 'CMakeCache.txt')
$gameRoot = ($cache | Where-Object { $_ -match '^PORTAL2_INSTALL_DIR:PATH=' }) -replace '^PORTAL2_INSTALL_DIR:PATH=', ''
$modRoot = Join-Path $PSScriptRoot 'game\portal2_native'
if (-not $gameRoot -or -not (Test-Path -LiteralPath (Join-Path $gameRoot 'portal2.exe'))) { throw 'Set PORTAL2_INSTALL_DIR in CMake to your Steam Portal 2 installation.' }
foreach ($name in @('client.dll', 'server.dll')) {
    $built = Join-Path $BuildDirectory "bin\$Configuration\$name"
    $deployed = Join-Path $modRoot "bin\$name"
    if (-not (Test-Path -LiteralPath $built) -or -not (Test-Path -LiteralPath $deployed)) { throw "Build and deploy $name first." }
    if ((Get-FileHash -LiteralPath $built).Hash -ne (Get-FileHash -LiteralPath $deployed).Hash) { throw "The deployed $name does not match the latest $Configuration build. Build stage-mod after closing the game." }
}
$arguments = @('-game', ('"' + $modRoot + '"'), '-insecure', '-novid', '-windowed', '-nosteamcloud')
if ($Map) {
    if ($Map -notmatch '^[A-Za-z0-9_/-]+$') { throw 'Map name contains unsupported characters.' }
    $arguments += @('+map', $Map)
}
Start-Process -FilePath (Join-Path $gameRoot 'portal2.exe') -WorkingDirectory $gameRoot -ArgumentList $arguments
