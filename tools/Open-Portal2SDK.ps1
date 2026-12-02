param(
    [switch]$ConfigureOnly,
    [ValidateSet('auto', 'vs2022', 'vs2026')][string]$Preset = 'auto'
)
$ErrorActionPreference = 'Stop'
$sdkRoot = Split-Path -Parent $PSScriptRoot
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path -LiteralPath $vswhere)) { throw 'Install Visual Studio 2022 or newer with Desktop development with C++.' }
$installations = & $vswhere -all -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -format json | ConvertFrom-Json
$editors = @($installations | Where-Object { Test-Path (Join-Path $_.installationPath 'Common7\IDE\devenv.exe') } | Sort-Object { [version]$_.installationVersion } -Descending)
if ($Preset -eq 'auto') {
    $selected = if ($editors.Count) { $editors[0] } else { $installations | Sort-Object { [version]$_.installationVersion } -Descending | Select-Object -First 1 }
    if (-not $selected) { throw 'No supported C++ toolchain was found.' }
    $Preset = if (([version]$selected.installationVersion).Major -ge 18) { 'vs2026' } else { 'vs2022' }
}
$major = if ($Preset -eq 'vs2026') { 18 } else { 17 }
$editor = $editors | Where-Object { ([version]$_.installationVersion).Major -eq $major } | Select-Object -First 1
Push-Location $sdkRoot
try {
    & cmake --preset $Preset
    if ($LASTEXITCODE) { throw "CMake configuration failed ($LASTEXITCODE)." }
} finally { Pop-Location }
$solution = Join-Path $sdkRoot "build\$Preset\Portal2SDK.sln"
if (-not (Test-Path -LiteralPath $solution)) { $solution = [IO.Path]::ChangeExtension($solution, '.slnx') }
if (-not (Test-Path -LiteralPath $solution)) { throw "Solution was not generated: $solution" }
$shortcutPath = Join-Path $sdkRoot 'Portal2SDK.lnk'
$shell = New-Object -ComObject WScript.Shell
$shortcut = $shell.CreateShortcut($shortcutPath)
$shortcut.TargetPath = $solution
$shortcut.WorkingDirectory = Split-Path -Parent $solution
$shortcut.Description = 'Generated Portal 2 SDK Visual Studio solution'
$shortcut.Save()
Write-Host "Solution: $solution"
Write-Host "Open Portal2SDK.lnk in the SDK root to open the generated solution."
Write-Host 'Select Release | Win32, then Build Solution. Game DLLs publish to the isolated mod.'
if ($ConfigureOnly) { exit 0 }
if (-not $editor) { throw "The $Preset C++ toolchain is installed, but its Visual Studio editor was not found." }
Start-Process -FilePath (Join-Path $editor.installationPath 'Common7\IDE\devenv.exe') -ArgumentList ('"' + $solution + '"')
