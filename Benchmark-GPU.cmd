@echo off
cd /d "%~dp0"
setlocal
set "EXE=build\Release\prism-render-bench.exe"
if not exist "%EXE%" set "EXE=build-gpu\Release\prism-render-bench.exe"
if not exist "%EXE%" (
 echo Build with Build-GPU-Test.cmd or Build-Spectrum.cmd first.
 exit /b 1
)
echo Measuring 1280x720 then 1920x1080 and 3840x2160 with actual hardware...
"%EXE%" --hardware 1280 720 20 || exit /b 1
"%EXE%" --hardware 1920 1080 20 || exit /b 1
"%EXE%" --hardware 3840 2160 20 || exit /b 1
endlocal
