Nectra Spectrum v1.0.0-RC1 — Windows x64 portable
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

Export performance: v0.23 reuses GPU readback storage and caches static
backgrounds. Hover over the export status to see timing details. For A/B
measurement, set NECTRA_SPECTRUM_EXPORT_BASELINE=1 before launching to
disable the new export optimizations (standard FFmpeg output only).

Render quality: Classic remains the default. Select Cinematic in the Bloom
inspector for four-sample edge coverage, FP16 GPU Bloom intermediates,
wider nine-tap blur and ordered dither. Export remains SDR/RGBA8. Cinematic
may run slower; revert to Classic for compatibility or speed.

Native NVENC (v0.28, experimental): ordinary portable builds use FFmpeg NVENC. A separate native build with -NativeSdkRoot enables the SDK path for opaque 8-bit H.264/HEVC/AV1 with solid background and no text/images. See README.md for optional GitHub workflow and local hardware tests.

Editing workflow (v0.29): save up to 64 personal design presets in the Design inspector. Use Quick output presets in the Export inspector. Ctrl+S saves the current project, Ctrl+Shift+S saves a new copy, Ctrl+O opens a project. Audio stays separate; portable binaries keep existing app settings.

RC1: output is accepted only after FFmpeg reports the expected final frame count. Closing with unsaved edits prompts to save or discard; active jobs must finish or be cancelled first. Windows hardware validation remains pending.
