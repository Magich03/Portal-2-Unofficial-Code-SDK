@echo off
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\Open-Portal2SDK.ps1" %*
exit /b %errorlevel%
