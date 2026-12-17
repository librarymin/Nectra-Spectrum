@echo off
setlocal
cd /d "%~dp0"
set "APP="
if exist "%~dp0PrismSpectrum.exe" set "APP=%~dp0PrismSpectrum.exe"
if not defined APP if exist "%~dp0dist" (
 for /f "delims=" %%D in ('dir /b /ad /o-d "%~dp0dist\PrismSpectrum-*" 2^>nul') do (
  if not defined APP if exist "%~dp0dist\%%D\PrismSpectrum.exe" set "APP=%~dp0dist\%%D\PrismSpectrum.exe"
 )
)
if not defined APP if exist "%~dp0build\Release\PrismSpectrum.exe" if exist "%~dp0build\Release\Qt6Core.dll" set "APP=%~dp0build\Release\PrismSpectrum.exe"
if not defined APP (
 echo No deployed executable found. Run Build-Prism.bat, or download the Windows portable package.
 pause
 exit /b 1
)
for %%A in ("%APP%") do set "APPDIR=%%~dpA"
if not exist "%APPDIR%ffmpeg.exe" if not defined PRISM_FFMPEG where ffmpeg >nul 2>nul || echo Audio/export require FFmpeg. Run Install-FFmpeg.bat if needed.
start "" /d "%APPDIR%" "%APP%"
