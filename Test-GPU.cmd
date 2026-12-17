@echo off
cd /d "%~dp0"
if not exist build\Release\prism-gpu-test.exe (
 echo Build the project with Build-Spectrum.cmd first.
 exit /b 1
)
echo Testing D3D12 software WARP device...
build\Release\prism-gpu-test.exe --warp || exit /b 1
echo Testing D3D12 hardware adapter...
build\Release\prism-gpu-test.exe --hardware || exit /b 1
echo DirectX 12 tests passed.
