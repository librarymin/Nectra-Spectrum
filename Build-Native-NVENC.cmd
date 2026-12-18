@echo off
setlocal
cd /d "%~dp0"
if "%~1"=="" (
 echo Usage: Build-Native-NVENC.cmd "C:\path\to\Video_Codec_SDK_13.x" ["C:\Qt\6.x.x\msvc2022_64"]
 exit /b 1
)
if not exist "%~1\Interface\nvEncodeAPI.h" if not exist "%~1\include\ffnvcodec\nvEncodeAPI.h" if not exist "%~1\nvEncodeAPI.h" (
 echo SDK Interface\nvEncodeAPI.h not found.
 exit /b 1
)
set "GUI=OFF"
if not "%~2"=="" (
 if not exist "%~2\bin\windeployqt.exe" (
  echo Qt MSVC kit not found.
  exit /b 1
 )
 set "GUI=ON"
)
cmake -S . -B build-native -G "Visual Studio 17 2022" -A x64 -DPRISM_ENABLE_NATIVE_NVENC=ON -DPRISM_BUILD_GUI=%GUI% "-DPRISM_NVENC_SDK=%~1" "-DCMAKE_PREFIX_PATH=%~2" || exit /b 1
cmake --build build-native --config Release || exit /b 1
ctest --test-dir build-native -C Release --output-on-failure || exit /b 1
if "%GUI%"=="ON" (
 "%~2\bin\windeployqt.exe" --release --qmldir "%CD%\qml" "%CD%\build-native\Release\NectraSpectrum.exe" || exit /b 1
 echo Launch build-native\Release\NectraSpectrum.exe
)
echo Native SDK build complete. Run Test-Native-NVENC.cmd before using Native mode.
endlocal
