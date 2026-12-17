@echo off
where ffmpeg >nul 2>nul
if not errorlevel 1 (
 echo FFmpeg is already available on PATH.
 pause
 exit /b 0
)
where winget >nul 2>nul
if errorlevel 1 (
 echo Windows Package Manager is unavailable. Get FFmpeg from https://ffmpeg.org/download.html and put ffmpeg.exe next to NectraSpectrum.exe or on PATH.
 pause
 exit /b 1
)
echo Install FFmpeg through Windows Package Manager from the Gyan.FFmpeg package?
choice /c YN /m "Continue"
if errorlevel 2 exit /b 0
winget install --id Gyan.FFmpeg -e --source winget
if errorlevel 1 (echo Installation did not complete.) else (echo Restart the launcher or sign out and back in so Windows refreshes PATH.)
pause
