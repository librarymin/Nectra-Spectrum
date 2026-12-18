@echo off
setlocal enabledelayedexpansion
cd /d "%~dp0"
set "EXE=build-native\Release\prism-direct-smoke.exe"
if not exist "%EXE%" (echo Build with Build-Native-NVENC.cmd first.& exit /b 1)
set "W=640"
set "H=360"
set "FPS=30"
if not "%~1"=="" set "W=%~1"
if not "%~2"=="" set "H=%~2"
if not "%~3"=="" set "FPS=%~3"
set /a EXPECTED=FPS*2
set "OUT=%TEMP%\Nectra-Spectrum-Native-%RANDOM%-%RANDOM%"
mkdir "%OUT%" || exit /b 1
for %%C in (h264 hevc av1) do (
 set "DEMUX=%%C"
 set "RATE=-r"
 if "%%C"=="av1" (
  set "DEMUX=obu"
  set "RATE=-framerate"
 )
 "%EXE%" %%C "%OUT%\video.%%C" !W! !H! !FPS! || exit /b 1
 ffmpeg -hide_banner -loglevel error -fflags +genpts !RATE! !FPS! -f !DEMUX! -i "%OUT%\video.%%C" -c:v copy "%OUT%\%%C.mkv" || exit /b 1
 set "FRAMES="
 for /f "usebackq delims=" %%F in (`ffprobe -v error -count_frames -select_streams v:0 -show_entries stream^=nb_read_frames -of default^=nw^=1:nk^=1 "%OUT%\%%C.mkv"`) do set "FRAMES=%%F"
 if not "!FRAMES!"=="!EXPECTED!" (echo %%C expected !EXPECTED! frames, got !FRAMES!& exit /b 1)
 ffmpeg -v error -i "%OUT%\%%C.mkv" -f null NUL || exit /b 1
 echo PASS: %%C !EXPECTED! decoded native frames
)
echo Sample folder: %OUT%
endlocal
