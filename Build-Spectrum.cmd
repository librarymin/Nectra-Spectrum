@echo off
setlocal
cd /d "%~dp0"
if "%~1"=="" (
 powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\Build-Portable.ps1"
) else (
 powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\Build-Portable.ps1" -QtRoot "%~1"
)
set "rc=%ERRORLEVEL%"
if not "%rc%"=="0" (
 echo Build failed. Read the error above; build output remains in the build directory.
 pause
)
exit /b %rc%
