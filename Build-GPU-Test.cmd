@echo off
setlocal
cd /d "%~dp0"
echo Building C++ core and D3D12 test without Qt...
cmake -S . -B build-gpu -G "Visual Studio 17 2022" -A x64 -DPRISM_BUILD_GUI=OFF || exit /b 1
cmake --build build-gpu --config Release || exit /b 1
ctest --test-dir build-gpu -C Release --output-on-failure || exit /b 1
echo Testing WARP...
build-gpu\Release\prism-gpu-test.exe --warp || exit /b 1
echo Testing hardware...
build-gpu\Release\prism-gpu-test.exe --hardware || exit /b 1
echo D3D12 GPU tests passed.
endlocal
