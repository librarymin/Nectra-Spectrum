@echo off
setlocal
cd /d "%~dp0"
set "APP="
if exist "%~dp0NectraSpectrum.exe" set "APP=%~dp0NectraSpectrum.exe"
if not defined APP if exist "%~dp0dist" (
 for /f "delims=" %%D in ('dir /b /ad /o-d "%~dp0dist\NectraSpectrum-*" 2^>nul') do (
  if not defined APP if exist "%~dp0dist\%%D\NectraSpectrum.exe" set "APP=%~dp0dist\%%D\NectraSpectrum.exe"
 )
)
if not defined APP if exist "%~dp0build\Release\NectraSpectrum.exe" if exist "%~dp0build\Release\Qt6Core.dll" set "APP=%~dp0build\Release\NectraSpectrum.exe"
if not defined APP (
 echo No deployed executable found. Run Build-Spectrum.bat, or download the Windows portable package.
 pause
 exit /b 1
)
for %%A in ("%APP%") do set "APPDIR=%%~dpA"
if not exist "%APPDIR%ffmpeg.exe" if not defined NECTRA_SPECTRUM_FFMPEG if not defined PRISM_FFMPEG where ffmpeg >nul 2>nul || echo Audio/export require FFmpeg. Run Install-FFmpeg.bat if needed.
start "" /d "%APPDIR%" "%APP%"
