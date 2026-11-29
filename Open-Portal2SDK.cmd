@echo off
setlocal
pushd "%~dp0"
cmake --preset windows-x86
if errorlevel 1 (
    popd
    exit /b 1
)
if /i "%~1"=="--configure-only" (
    popd
    exit /b 0
)
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\Open-Portal2SDK.ps1"
set "P2_OPEN_RESULT=%ERRORLEVEL%"
popd
exit /b %P2_OPEN_RESULT%
