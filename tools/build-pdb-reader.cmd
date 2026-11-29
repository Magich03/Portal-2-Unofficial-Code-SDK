@echo off
setlocal
set "SDKROOT=%~dp0.."
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 exit /b %errorlevel%
if not exist "%SDKROOT%\build\tools" mkdir "%SDKROOT%\build\tools"
cl /nologo /EHsc /W4 /I"C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\DIA SDK\include" "%~dp0pdb_interfaces.cpp" /Fo:"%SDKROOT%\build\tools\pdb_interfaces.obj" /Fe:"%~dp0pdb_interfaces.exe" /link ole32.lib oleaut32.lib
exit /b %errorlevel%
