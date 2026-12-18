param([string]$QtRoot = "", [switch]$CI, [string]$NativeSdkRoot = "")
$ErrorActionPreference = 'Stop'
Set-Location (Split-Path -Parent $PSScriptRoot)
$root = (Get-Location).Path
function Invoke-Native {
    param([string]$Program, [string[]]$Arguments)
    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Program failed (exit $LASTEXITCODE)" }
}
if (-not $QtRoot) {
    $candidates = @(@($env:QT_ROOT_DIR, $env:QT_ROOT, $env:QTDIR) | Where-Object { $_ })
    $detected = Get-ChildItem -Path 'C:\Qt\*\msvc2022_64','C:\Qt\*\msvc2019_64' -Directory -ErrorAction SilentlyContinue | Sort-Object FullName -Descending
    $candidates += @($detected | ForEach-Object { $_.FullName })
    foreach ($candidate in $candidates) {
        if (Test-Path (Join-Path $candidate 'bin\windeployqt.exe')) { $QtRoot = $candidate; break }
    }
}
if (-not $QtRoot -or -not (Test-Path (Join-Path $QtRoot 'bin\windeployqt.exe'))) {
    throw 'Qt MSVC 64-bit kit not found. Install Qt 6.5+ with Qt Multimedia and pass the kit directory to Build-Spectrum.bat.'
}
$QtRoot = (Resolve-Path $QtRoot).Path
$env:PATH = "$QtRoot\bin;$env:PATH"
if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) { throw 'CMake is missing from PATH. Install Visual Studio 2022 C++ desktop development and CMake.' }
$native = [bool]$NativeSdkRoot
if ($native) {
    $NativeSdkRoot = (Resolve-Path $NativeSdkRoot).Path
    $header = @(@("$NativeSdkRoot\Interface\nvEncodeAPI.h","$NativeSdkRoot\include\ffnvcodec\nvEncodeAPI.h","$NativeSdkRoot\nvEncodeAPI.h") | Where-Object { Test-Path $_ })
    if (-not $header) { throw 'NVENC SDK 13.x header not found.' }
}
$build = Join-Path $root $(if ($native) { 'build-native-portable' } else { 'build' })
$nativeFlag = if ($native) { 'ON' } else { 'OFF' }
Invoke-Native 'cmake' @('-S', $root, '-B', $build, '-G', 'Visual Studio 17 2022', '-A', 'x64', "-DCMAKE_PREFIX_PATH=$QtRoot", '-DPRISM_BUILD_GUI=ON', '-DBUILD_TESTING=ON', "-DPRISM_ENABLE_NATIVE_NVENC=$nativeFlag", "-DPRISM_NVENC_SDK=$NativeSdkRoot")
Invoke-Native 'cmake' @('--build', $build, '--config', 'Release', '--parallel')
Invoke-Native 'ctest' @('--test-dir', $build, '-C', 'Release', '--output-on-failure')
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss-fff'
$dist = Join-Path $root "dist\NectraSpectrum-$stamp"
New-Item -Path (Join-Path $root "dist") -ItemType Directory -Force | Out-Null
New-Item -Path $dist -ItemType Directory | Out-Null
$exe = Join-Path $dist 'NectraSpectrum.exe'
Copy-Item (Join-Path $build 'Release\NectraSpectrum.exe') $exe
Invoke-Native (Join-Path $QtRoot 'bin\windeployqt.exe') @('--release','--no-system-d3d-compiler','--qmldir',(Join-Path $root 'qml'),$exe)
# Windows 10/11 provides a current compiler; never ship a stale app-local DLL.
$localCompiler = Join-Path $dist 'd3dcompiler_47.dll'
if (Test-Path $localCompiler) { Remove-Item -LiteralPath $localCompiler }
if (-not (Test-Path (Join-Path $env:WINDIR 'System32\d3dcompiler_47.dll'))) { throw 'Windows system D3D compiler is unavailable.' }
foreach ($required in @('NectraSpectrum.exe', 'Qt6Core.dll', 'Qt6Gui.dll', 'Qt6Qml.dll', 'Qt6Quick.dll', 'Qt6QuickControls2.dll', 'Qt6Multimedia.dll', 'platforms\qwindows.dll')) {
    if (-not (Test-Path (Join-Path $dist $required))) { throw "Missing deployed dependency: $required" }
}
Copy-Item -Path 'Run-Spectrum.cmd','Run-Spectrum.bat','Install-FFmpeg.bat','PORTABLE-README.txt' -Destination $dist
if ($native) { Get-Content -LiteralPath $header[0] -TotalCount 35 | Set-Content -Encoding UTF8 -LiteralPath (Join-Path $dist 'NVENC-HEADER-NOTICE.txt') }
# Include the repository license if present (the user's GitHub license is not modified).
if (Test-Path (Join-Path $root 'LICENSE')) { Copy-Item (Join-Path $root 'LICENSE') $dist }
# Preserve relevant Qt notices shipped with the kit, if available.
foreach ($notice in @('LICENSES','LICENSE.LGPL3','LICENSE.GPL3','LICENSE.FDL')) {
    $source = Join-Path $QtRoot $notice
    if (Test-Path $source) { Copy-Item $source $dist -Recurse }
}
# Test from the deployed directory and remove Qt's SDK bin from PATH.
$env:PATH = (($env:PATH -split ';') | Where-Object { $_ -ne "$QtRoot\bin" }) -join ';'
# Emit Qt/QML startup diagnostics on Windows even for the GUI executable.
$env:QT_FORCE_STDERR_LOGGING = '1'
$env:QT_MESSAGE_PATTERN = '%{type}: %{message}'
$smokeOut = Join-Path $dist 'smoke-stdout.log'
$smokeErr = Join-Path $dist 'smoke-stderr.log'
$process = Start-Process -FilePath $exe -ArgumentList '--smoke-test' -WorkingDirectory $dist -RedirectStandardOutput $smokeOut -RedirectStandardError $smokeErr -PassThru
$finished = $process.WaitForExit(60000)
if (-not $finished) { $process.Kill(); $process.WaitForExit() }
foreach ($log in @($smokeOut, $smokeErr)) {
    if (Test-Path $log) {
        Write-Host "=== $(Split-Path $log -Leaf) ==="
        Get-Content $log -Encoding UTF8
    }
}
if (-not $finished) { throw 'Portable smoke test timed out' }
if ($process.ExitCode -ne 0) { throw "Portable project/GUI smoke test failed (exit $($process.ExitCode))" }
Remove-Item $smokeOut, $smokeErr -ErrorAction SilentlyContinue
$versionLine = Select-String -LiteralPath (Join-Path $root 'CMakeLists.txt') -Pattern '^project\(NectraSpectrum VERSION ([0-9]+\.[0-9]+\.[0-9]+) '
if (-not $versionLine) { throw 'Project version not found.' }
$version = $versionLine.Matches[0].Groups[1].Value
$releaseLine = Select-String -LiteralPath (Join-Path $root 'CMakeLists.txt') -Pattern '^set\(NECTRA_RELEASE_SUFFIX "(-[A-Za-z0-9.-]+)"\)'
if ($releaseLine) { $version += $releaseLine.Matches[0].Groups[1].Value }
elseif ($version.StartsWith('0.') -and $version.EndsWith('.0')) { $version = $version.Substring(0,$version.Length-2) }
$suffix = if ($native) { "native-experimental-$stamp" } else { $stamp }
$artifact = Join-Path $root "dist\Nectra-Spectrum-v$version-win64-$suffix.zip"
Compress-Archive -Path (Join-Path $dist '*') -DestinationPath $artifact
Write-Host "Portable executable: $exe"
Write-Host "Portable ZIP: $artifact"
if ($CI) { Write-Host 'Windows portable build and smoke test completed.' }
