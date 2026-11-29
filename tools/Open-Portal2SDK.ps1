$ErrorActionPreference = 'Stop'
$sdkRoot = Split-Path -Parent $PSScriptRoot
$solution = Join-Path $sdkRoot 'build\cmake\windows-x86\Portal2SDK.sln'
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path -LiteralPath $solution)) {
    throw 'Generate the solution first with Open-Portal2SDK.cmd or cmake --preset windows-x86.'
}
$installation = $null
if (Test-Path -LiteralPath $vswhere) {
    $installation = & $vswhere -latest -version '[17.0,18.0)' -products Microsoft.VisualStudio.Product.Community Microsoft.VisualStudio.Product.Professional Microsoft.VisualStudio.Product.Enterprise -property installationPath
}
if ($installation) {
    $editor = Join-Path $installation 'Common7\IDE\devenv.exe'
    if (Test-Path -LiteralPath $editor) {
        Start-Process -FilePath $editor -ArgumentList ('"' + $solution + '"')
        exit 0
    }
}
Write-Host "Modern solution generated: $solution"
Write-Host 'Visual Studio 2022 editor was not found. Build Tools can compile but have no editor.'
Write-Host 'Install Visual Studio 2022 with Desktop development with C++ to open the solution.'
exit 2
