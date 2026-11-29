param(
    [Parameter(ValueFromRemainingArguments=$true)]
    [string[]] $ReaArguments
)
$ErrorActionPreference = 'Stop'
$sdkRoot = Split-Path $PSScriptRoot -Parent
$workspace = Split-Path (Split-Path $sdkRoot -Parent) -Parent
$entry = Join-Path $workspace 'work\rea-runtime\node_modules\rea-agents\scripts\rea.mjs'
if (-not (Test-Path -LiteralPath $entry)) {
    throw "REA 6.4.0 is missing at $entry. Restore the workspace-local REA installation."
}
$previousGhidra = $env:GHIDRA_INSTALL_DIR
$previousProvider = $env:REA_ANALYSIS_PROVIDER
$previousTimeout = $env:REA_GHIDRA_STARTUP_TIMEOUT_MS
try {
    $env:GHIDRA_INSTALL_DIR = 'D:\tools\ghidra_12.1.4_PUBLIC'
    $env:REA_ANALYSIS_PROVIDER = 'ghidra'
    $env:REA_GHIDRA_STARTUP_TIMEOUT_MS = '1800000'
    & node $entry @ReaArguments
    if ($LASTEXITCODE -ne 0) { throw "REA failed with exit code $LASTEXITCODE" }
} finally {
    $env:GHIDRA_INSTALL_DIR = $previousGhidra
    $env:REA_ANALYSIS_PROVIDER = $previousProvider
    $env:REA_GHIDRA_STARTUP_TIMEOUT_MS = $previousTimeout
}
