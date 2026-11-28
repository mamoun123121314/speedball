@echo off
powershell.exe -NoLogo -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "%~dp0smoke-installer.ps1" -Installer "%~dp0Speedball-setup.exe"
exit /b %ERRORLEVEL%
