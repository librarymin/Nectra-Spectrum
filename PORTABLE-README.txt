Nectra Spectrum v0.22.2 — Windows x64 portable
===================================================
Extract the ENTIRE ZIP before starting NectraSpectrum.exe or Run-Spectrum.bat.
Keep the Qt DLLs, platform plugins and QML folders alongside the executable.
Windows 10/11 x64. Install the Visual C++ 2015-2022 x64 Redistributable
from Microsoft if the system reports a missing VC runtime.

Audio decoding and export require an external FFmpeg installation.
Run Install-FFmpeg.bat to optionally install it using winget, or get it
from https://ffmpeg.org/download.html and put ffmpeg.exe in this folder.
Alternatively set NECTRA_SPECTRUM_FFMPEG to the full path of ffmpeg.exe.
The legacy PRISM_FFMPEG variable remains supported.
FFmpeg is not included in the archive. Native NVIDIA SDK encoding is not
enabled in the standard build; FFmpeg NVENC requires suitable FFmpeg,
driver and GPU. GPU rendering can fall back to CPU.

Qt 6 is dynamically linked and available under applicable open-source
licenses (LGPLv3/GPL or commercial terms). Qt source and license texts:
https://www.qt.io/download-open-source
https://doc.qt.io/qt-6/licensing.html
https://download.qt.io/archive/qt/6.8/6.8.3/submodules/
Users may replace compatible Qt libraries. Review applicable notices and
source availability before publicly redistributing this package.

Preview FPS is independent from the export FPS. Select 30 or 60 in the
preview toolbar. The measured preview FPS counts frames generated, not
monitor refresh. The app uses the Windows system D3DCompiler_47.dll.
