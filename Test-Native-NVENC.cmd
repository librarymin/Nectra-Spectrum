@echo off
setlocal enabledelayedexpansion
cd /d "%~dp0"
set "EXE=build-native\Release\prism-direct-smoke.exe"
if not exist "%EXE%" (echo Build with Build-Native-NVENC.cmd first.& exit /b 1)
set "OUT=%TEMP%\Nectra-Spectrum-Native-%RANDOM%-%RANDOM%"
mkdir "%OUT%" || exit /b 1
for %%C in (h264 hevc) do (
 "%EXE%" %%C "%OUT%\video.%%C" || exit /b 1
 ffmpeg -hide_banner -loglevel error -fflags +genpts -r 30 -f %%C -i "%OUT%\video.%%C" -c:v copy "%OUT%\%%C.mkv" || exit /b 1
 set "FRAMES="
 for /f "usebackq delims=" %%F in (`ffprobe -v error -count_frames -select_streams v:0 -show_entries stream^=nb_read_frames -of default^=nw^=1:nk^=1 "%OUT%\%%C.mkv"`) do set "FRAMES=%%F"
 if not "!FRAMES!"=="60" (echo %%C expected 60 frames, got !FRAMES!& exit /b 1)
 ffmpeg -v error -i "%OUT%\%%C.mkv" -f null NUL || exit /b 1
 echo PASS: %%C 60 decoded native frames
)
echo Sample folder: %OUT%
endlocal
