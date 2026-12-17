# Nectra Spectrum

**Professional Audio Visualizer**

A Windows desktop studio for turning music into customizable, audio-reactive visuals and high-quality videos. Nectra Spectrum combines a C++20 audio analysis engine with DirectX 12 graphics, a Qt Quick editor, and an offline FFmpeg export pipeline.

**v0.22.2 · Public Preview · Windows x64**

[Download the latest release](https://github.com/librarymin/Nectra-Spectrum/releases) · [Features](#features) · [Getting started](#getting-started) · [Build from source](#build-from-source) · [Roadmap](#roadmap)

## Color gallery

| Aurora | Sakura | Champagne |
| :---: | :---: | :---: |
| ![Aurora](qml/presets/0.png) | ![Sakura](qml/presets/7.png) | ![Champagne](qml/presets/10.png) |
| **Neon Circuit** | **Rose Gold** | **Lavender Mist** |
| ![Neon Circuit](qml/presets/12.png) | ![Rose Gold](qml/presets/15.png) | ![Lavender Mist](qml/presets/17.png) |

*Examples rendered by the built-in CPU reference engine using its demo signal. These are representative visual outputs, not screenshots of the editor. Actual results depend on music and settings.*

Choose from 18 built-in color palettes, or create and save your own design.

## Features

### Visual design and motion

- Ten visualization modes, including circular spectrum bars, waves, dots, waveform, orb, radar and particles.
- Customizable three-color gradients, backgrounds, bar width, spacing, direction and caps.
- Album artwork, background images, song title and artist overlays.
- Audio-reactive bloom, pulse, shockwaves, rotation, zoom and particles.
- Motion presets: Off, Drift, Orbit, Impact and Glitch.
- Editable effect routing from frequency bands, full-range energy and beat signals.

### Audio analysis

- FFT-based spectral analysis with logarithmic frequency bands.
- Configurable sensitivity, dynamic range and smoothing.
- Enhanced spectrum dynamics with automatic gain control (AGC), attack/release envelopes and soft-knee compression.
- Beat and onset detection, waveform preview and beat-synchronized keyframe generation.

### Editing workspace

- Independent 30/60 FPS preview selection with measured frame generation rate.
- Up to six visualizer layers with adjustable opacity, scale, position and rotation.
- Keyframe timeline with easing, waveform display, beat markers and snapping.
- Timeline-scoped undo/redo, reusable design presets and project save/load.
- Session autosave, recovery, recent projects and Dark, Light and Pastel Sky UI themes.

### Rendering and export

- DirectX 12 off-screen rendering with HLSL shaders and bloom post-processing.
- CPU reference renderer as a fallback when GPU rendering is unavailable.
- Offline frame-based rendering: no need to play the entire song in real time to export it.
- Output up to 3840 × 2160 at 60 FPS.
- Landscape, portrait and square video presets.
- Independent rendering and encoding device selection, with FFmpeg NVIDIA NVENC support where available.

## Export formats

| Format | Container | Output | Audio |
| --- | --- | --- | --- |
| H.264 / AVC | MP4, MKV | 8-bit | AAC |
| H.265 / HEVC | MP4, MKV | 8-bit or 10-bit | AAC |
| AV1 | MP4, MKV | 8-bit or 10-bit | AAC |
| Apple ProRes 4444 / XQ | MOV | Optional alpha | PCM |
| PNG image sequence | PNG | RGB8 or RGBA8 | Not included |

H.264, HEVC and AV1 offer CPU encoding or NVIDIA NVENC, subject to the installed FFmpeg build, GPU and driver. ProRes and PNG encoding run on the CPU; graphics rendering can still use DirectX 12.

The current renderer uses RGBA8 internally. Higher-bit-depth codec output is intended for format compatibility and does not constitute native 10-bit rendering or HDR.

## Getting started

### Requirements

- Windows 10 or 11, 64-bit.
- DirectX 12-compatible GPU recommended (CPU fallback available).
- FFmpeg for audio decoding and export.
- A supported NVIDIA GPU and up-to-date driver for NVENC (optional).
- Microsoft Visual C++ x64 Redistributable if required by the system.

### Portable installation

1. Download the Windows x64 portable ZIP from [Releases](https://github.com/librarymin/Nectra-Spectrum/releases).
2. Extract the **entire** archive into a new folder. Keep the bundled Qt DLLs, plugins and QML folders together.
3. Run `NectraSpectrum.exe`.
4. If FFmpeg is not installed, run the included `Install-FFmpeg.bat` when available, or obtain FFmpeg from [ffmpeg.org](https://ffmpeg.org/download.html). Place `ffmpeg.exe` next to the application or add it to PATH. Alternatively, set `NECTRA_SPECTRUM_FFMPEG` to its full executable path.

**Note:** v0.22.2 completes the public-facing Nectra Spectrum branding. Earlier project files, presets, recovery data and user settings remain compatible. The current editor primarily uses Korean UI labels.

### Basic workflow

1. Load an audio file.
2. Choose a visualization mode and a palette in the Design gallery.
3. Customize sensitivity, colors, effects and motion.
4. Preview at 30 or 60 FPS and edit the timeline if needed.
5. Choose resolution, output frame rate, codec, quality and encoding device.
6. Export the video or image sequence.

For a first export, try 1920 × 1080, 60 FPS, H.264 / MP4, and Auto graphics and encoder settings. Preview FPS and export FPS are independent.

## Architecture

```mermaid
flowchart LR
    A[Audio file] --> B[FFmpeg PCM decoding]
    B --> C[FFT and beat analysis]
    C --> D[Scene and timeline engine]
    D --> E[DirectX 12 or CPU rendering]
    E --> F[Image and text compositing]
    F --> G[Editor preview]
    F --> H[FFmpeg encoding / PNG sequence]
    A -. Original audio .-> H
```

The rendering pipeline is hybrid: audio analysis, scene generation and parts of compositing remain on the CPU, while DirectX 12 accelerates visual primitive rendering and bloom. Rendering and video encoding are separate stages.

| Component | Technology |
| --- | --- |
| Desktop editor | Qt 6, Qt Quick / QML, Qt Multimedia |
| Core engine | C++20 |
| Graphics | DirectX 12, HLSL, CPU reference renderer |
| Audio analysis | FFT, spectrum dynamics, beat detection |
| Media pipeline | FFmpeg, NVIDIA NVENC (optional) |
| Build and validation | CMake, MSVC, CTest, GitHub Actions |

## Build from source

Install Visual Studio 2022 with Desktop development with C++, CMake 3.21 or newer, and Qt 6.5+ for MSVC x64 with Qt Multimedia. The Windows CI uses Qt 6.8.3.

```powershell
git clone https://github.com/librarymin/Nectra-Spectrum.git
cd Nectra-Spectrum
.\Build-Spectrum.bat "C:\Qt\6.8.3\msvc2022_64"
```

Adjust the Qt path to match your installation. The build script compiles the release, runs tests, deploys Qt and creates a portable ZIP in `dist/`. Use the executable inside the extracted portable folder.

The [Windows portable build workflow](.github/workflows/windows-build.yml) also builds and packages the application through GitHub Actions.

For core development without the Qt GUI:

```sh
cmake -S . -B build-core -DPRISM_BUILD_GUI=OFF -DBUILD_TESTING=ON
cmake --build build-core --config Release
ctest --test-dir build-core -C Release --output-on-failure
```

On non-Windows platforms this builds the portable core and CPU reference path, not the full Windows DirectX 12 application.

### Repository structure

```text
app/        Qt controller and desktop rendering integration
core/       Audio analysis, visualization, dynamics and timeline
gpu/        DirectX 12 backend, CPU reference and bloom
qml/        Editor UI and color preset thumbnails
shaders/    HLSL graphics and post-processing shaders
tools/      CLI, rendering benchmarks and build utilities
tests/      Regression and rendering contract tests
examples/   Example project and beat marker data
```

## Development status

| Area | Status |
| --- | --- |
| Spectrum engine, palettes and motion | Implemented |
| 30/60 FPS editor preview | Implemented |
| DirectX 12 rendering and CPU fallback | Implemented |
| FFmpeg offline export and NVENC selection | Implemented |
| Timeline, project management and recovery | Implemented |
| Native direct-to-NVENC encoder | Experimental; disabled in standard builds |

The portable core regression suite includes 18 tests. v0.22.2 is a branding-only update, with no changes to the rendering or audio algorithms. The Windows build workflow includes CTest and a packaged GUI smoke test. Real-world preview and export performance depend on hardware, visual complexity, output resolution and encoder settings.

### Roadmap

- **v0.22.2 (completed):** Nectra Spectrum branding across the executable, UI and distribution.
- **v0.23 and beyond:** Improve 4K/60 FPS rendering throughput, GPU/CPU synchronization and readback overhead.
- Refine spectrum motion, bloom, gradients and overall visual quality.
- Expand design customization, editing workflow and preset examples.
- Explore native higher-precision render targets and stable direct GPU-to-encoder processing.

These are development goals, not guaranteed release commitments. AI stem separation is not a current requirement.

## Feedback

For bugs or feature requests, use [GitHub Issues](https://github.com/librarymin/Nectra-Spectrum/issues). Include the application version, Windows version, GPU, relevant export settings, and any error message or log.

## Licensing and dependencies

See the [repository license](https://github.com/librarymin/Nectra-Spectrum/blob/main/LICENSE) for project licensing. See [PORTABLE-README.txt](PORTABLE-README.txt) for Qt deployment and external FFmpeg notes. Third-party libraries and tools retain their respective licenses.

## Author

Developed under the **Nectra** product family by [librarymin](https://github.com/librarymin).

Nectra Spectrum — Professional Audio Visualizer
