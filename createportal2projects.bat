@echo off
setlocal
call "%~dp0Open-Portal2SDK.cmd" -ConfigureOnly %*
set "result=%ERRORLEVEL%"
if not "%result%"=="0" (
    echo.
    echo Project generation failed. See the error above.
    if not defined CI pause
)
exit /b %result%
