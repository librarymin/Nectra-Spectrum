# Nectra Spectrum

**Professional Audio Visualizer**

A Windows desktop studio for turning music into customizable, audio-reactive visuals and high-quality videos. Nectra Spectrum combines a C++20 audio analysis engine with DirectX 12 graphics, a Qt Quick editor, and an offline FFmpeg export pipeline.

**v1.0.0-RC1 · Release Candidate · Windows x64**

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

The renderer produces RGBA8 frames. Cinematic mode uses higher-precision Bloom intermediates only. Higher-bit-depth codec output is intended for format compatibility and does not constitute native 10-bit rendering or HDR.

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

## v1.0.0-RC1 — release stability

- Exact frame count for half-open clip ranges: 1.005 seconds at 60 FPS produces 61 frames, not 60. Audio trimming applies to the audio input rather than the video output.
- Validate the final FFmpeg progress frame count and completion marker before publishing video or PNG output. A two-minute lack of progress during finalization stops a stalled encoder; cancellation and partial-file cleanup remain supported.
- Reject video export when the linked audio file no longer exists. PNG export can still use the already analyzed PCM.
- Prompt to save or discard unsaved work on close; active jobs must finish or be cancelled first. Discarding the current session does not remove an unclaimed previous-session recovery file.
- Load project defaults before applying stored settings so older or partial projects no longer inherit unrelated settings. Project schema version 8 and design preset format are retained. Audio itself is not embedded.
- Windows deployment checks additional Qt DLLs and produces RC1-named portable ZIPs using the existing GitHub Actions artifact pattern.

Validation: all 23 portable C++ regression tests and 4 FFmpeg integration scripts passed (ordinary codecs, 10-bit and alpha, software-generated native mux, and non-frame-aligned clip duration). Windows Qt smoke and D3D12/NVENC hardware validation remain pending. See [RC1 release checklist](docs/RC1-VALIDATION.md).

## v0.29 editing workflow

- **Personal design library:** save up to 64 named visual designs, apply, rename or delete them in the Design inspector. Names are case-insensitive, duplicates are rejected, and the library persists across restarts in local application settings. The snapshot includes style, colors, geometry, glow, optics, motion and particle settings. It does not include audio, images, title/artist text, routing, layer automation or export settings. JSON design import/export remains available for sharing.
- **Quick output profiles:** choose a profile in the Export inspector and fine-tune the individual controls afterward. Profiles change resolution, frame rate, quality, codec, bit depth, container and alpha mode, but preserve renderer, encoder device and clip range.

| Profile | Resolution | FPS | Codec / output |
|---|---|---:|---|
| Fast | 1280×720 | 30 | H.264 MP4 |
| Full HD | 1920×1080 | 30 | H.264 MP4 |
| Full HD 60 | 1920×1080 | 60 | H.264 MP4 |
| 4K master | 3840×2160 | 60 | AV1 MP4, 8-bit, highest quality |
| Vertical | 1080×1920 | 60 | H.264 MP4 |
| Transparent | 1920×1080 | 60 | RGBA PNG sequence, no audio |

- **Project quick-save:** Ctrl+S (or Save) writes back to the current project after its initial Save As or Open. Ctrl+Shift+S opens Save As; Ctrl+O opens a project. Recovered autosaves require a new Save As to avoid overwriting unrelated projects. Project schema remains version 8, and audio files remain separate from projects.
- **Validation:** the new portable profile test and all 21 existing portable regression tests passed. Windows packaged smoke-test coverage now includes personal preset storage across controller lifetimes, duplicate rejection, rename/delete, design/output isolation and quick-save round trips. The new Qt checks and real Windows GPU output still need CI/hardware validation.

## v0.28 experimental Native NVENC

The optional DirectX 12 NVENC backend now supports H.264, HEVC and AV1 8-bit output in MP4/MKV. It selects an NVIDIA D3D12 adapter, queries codec/input-format/dimension capabilities, passes registered D3D12 resource handles with explicit fences, and transfers compressed packets rather than raw RGBA frames to the file/mux stage. Native AV1 emits low-overhead OBUs with validated lengths and temporal delimiters. The standard graphics and FFmpeg NVENC paths remain unchanged.

Native mode still requires a **solid opaque background, no title/artist text, no background/cover images, an NVIDIA D3D12 GPU, compatible driver and SDK-enabled build**. The current encoder processes one texture at a time; it is not a fully asynchronous native encoder pipeline. If any requirement, encoding operation, or mux validation fails, the application restarts rendering on the standard FFmpeg NVENC path, preserving the requested codec and project. It does not silently choose a CPU encoder for a requested native export. The first two packets are independently mux-tested before rendering the remainder; the final mux must report the expected video frame count before publication. Status reports mean render and encode times plus total time.

### Build the experimental native portable

Regular GitHub Actions builds remain SDK-free. To compile a native portable without changing the normal workflow, copy the content of [docs/windows-native-build.yml](docs/windows-native-build.yml) to a new GitHub workflow at `.github/workflows/windows-native-build.yml`, commit it to main, then manually run **Windows native NVENC experimental** in Actions. The template checks out FFmpeg's pinned `n13.0.19.0` NVENC interface headers and builds with the SDK flag enabled. It uses the installed NVIDIA driver at runtime; it does not redistribute the driver or proprietary SDK samples.

Alternatively, with Qt/MSVC installed and NVIDIA Video Codec SDK 13.x or compatible interface headers downloaded:

```powershell
./tools/Build-Portable.ps1 -QtRoot "C:\Qt\6.8.3\msvc2022_64" -NativeSdkRoot "C:\SDK\Video_Codec_SDK_13"
```

For a local GPU smoke test, build via `Build-Native-NVENC.cmd` and run `Test-Native-NVENC.cmd` (640×360 at 30 FPS), then `Test-Native-NVENC.cmd 3840 2160 60` on a capable GPU. The script verifies decoded frame counts with FFmpeg/ffprobe for all three codecs. A non-AV1 GPU may fail the AV1 test as expected. Native portable CI builds only confirm compilation and packaged GUI startup, not actual native encoding on hardware.

Development verification: 21 portable C++ regression tests passed, and 12 FFmpeg stream-copy integration cases passed using **software-generated** H.264/HEVC/AV1 elementary streams (2-frame probes and 61-frame clips with audio, MP4/MKV). Reproduce using `python tests/test_native_mux.py build-core/prism-native-mux-plan` with FFmpeg encoders libx264, libx265 and libaom-av1 installed. Windows SDK compilation, real NVIDIA GPU encoding, color fidelity and performance are not verified here. See [NVIDIA SDK 13.0 programming guide](https://docs.nvidia.com/video-technologies/video-codec-sdk/13.0/nvenc-video-encoder-api-prog-guide/index.html) for D3D12 resource/fence contracts.

## v0.27 optical design

![Optics preset comparison](docs/optics-gallery.jpg)

The optical controls are independent of the audio response, color palette, render quality and motion presets. All four intensities default to zero, so prior projects retain their original appearance. Select an optical preset in the Bloom/particles inspector, then adjust the individual sliders.

| Preset | Halo | Prismatic core | Particle depth | Echo tint |
| --- | ---: | ---: | ---: | ---: |
| Off | 0 | 0 | 0 | 0 |
| Prism | 46 | 90 | 42 | 65 |
| Nebula | 82 | 38 | 95 | 85 |
| Glass | 15 | 65 | 25 | 35 |

- **Halo:** two reactive light rings and gently orbiting arcs around circular spectrum styles.
- **Prismatic core:** inset two-tone highlights on radial and linear bar geometry, without changing the bar length.
- **Particle depth:** 2.5D perspective, size, opacity and layered foreground/background dust. This is not a volumetric 3D simulation.
- **Echo tint:** older echo geometry gradually takes on the accent color; requires the existing Echo amount to be greater than zero.
- All effects share the existing primitive render path, preserve alpha and do not add full-resolution post-processing passes. Additional primitives can increase render cost; choose Off for the original workload.
- Project and design-preset persistence supports the optional fields; color and motion presets remain separately adjustable.

The gallery is a CPU-reference render of the same demo scene, palette and time. Reproduce using `prism-optics-gallery output-directory` or render music with `prism-cli ... --cinematic --preset=12 --motion=2 --optics=1`. Optics 0/1/2/3 maps to Off/Prism/Nebula/Glass. Existing FFT, Cinematic Bloom, D3D12 streaming export and encoder settings are unchanged. Windows GUI and GPU validation is still required.

## v0.26 streaming export

The standard FFmpeg export path now composites directly from a fence-complete, read-only D3D12 readback view instead of copying every layer into a second tightly packed CPU buffer. Qt reads the original premultiplied RGBA8 rows with their aligned pitch; the view is released before the GPU slot is reused. GPU-to-host readback itself is still required. The final composed image owns its memory, and native NVENC is unchanged.

Each frame is queued immediately after composition instead of waiting for the entire GPU batch. The existing bounded FIFO, ordered frame indices, cancellation and CPU fallback remain; after a partial batch failure only unpublished scenes are re-rendered. The existing renderer, shaders, post-processing, final pixel format, FFmpeg settings and pipe limits are unchanged.

For a focused A/B comparison, use the same project, clip, render quality, codec and encoder. Launch from Command Prompt in the portable folder:

```bat
set NECTRA_SPECTRUM_EXPORT_V25=1
NectraSpectrum.exe
```

Close the program, then unset the variable and repeat:

```bat
set NECTRA_SPECTRUM_EXPORT_V25=
NectraSpectrum.exe
```

This flag selects the previous staged batch/copy path while retaining the v0.23 cache and pipe optimizations. Clear `NECTRA_SPECTRUM_EXPORT_BASELINE` as well for this focused comparison. Status adds mean queue wait time R/E (render producer waiting on a full queue / encoder consumer waiting on an empty queue). Compare total export time, not the sum of overlapping stage means. At 3840×2160 each avoided host copy is 33,177,600 bytes (31.64 MiB), or 1.99 GB/s at 60 frames/s; that is logical copy volume, not measured throughput. Actual GPU speedup depends on memory and encoder bottlenecks. The portable regression suite passed all 20 tests, including padded-view and truncated-row checks; a 12-frame 640×360 60 FPS Cinematic/Impact CPU-reference comparison matched v0.25 byte for byte. The Windows packaged smoke test additionally checks padded-view Qt compositing and stream cancellation. To exercise actual D3D12 readback equality after building on Windows, run `build\Release\prism-gpu-test.exe --warp` or `--hardware`. These Windows checks have not been run in the portable development environment.

## v0.25 music response

Enhanced is unchanged by default. In the audio inspector, choose Balanced (frequency-dependent envelopes), Impact (quick attacks and shorter releases), or Fluid (longer, smoother motion). The transient slider adds a bounded attack emphasis to the spectrum and to enabled motion effects; zero disables the extra emphasis while retaining the selected profile. Existing projects without these fields load the original response. Legacy FFT ignores these options. Beat and BPM detection remain unchanged.

CLI: `--response=0..3` (Enhanced, Balanced, Impact, Fluid), `--transient=0..100` (default 50).

## v0.24 cinematic rendering

![Classic and Cinematic quality comparison](docs/quality-comparison.jpg)

*Comparison rendered by the CPU reference engine with the same scene, palette, frame and resolution. The detail panel enlarges the identical edge region; the GPU mode uses FP16 Bloom intermediates rather than the CPU reference's FP32 storage.*

Select **Render quality → Cinematic** in the Bloom / particles inspector. Classic remains the initial default and is used when loading older projects without the new setting.

| Feature | Classic | Cinematic |
| --- | --- | --- |
| Edge coverage | Single analytic pixel sample | Four rotated subpixel coverage samples |
| Bloom blur | Five-tap separable kernel | Wider nine-tap separable kernel |
| Bloom intermediate | RGBA8 | GPU RGBA16F / CPU float32 |
| Final layer | RGBA8 | RGBA8 with stable ordered dither in the Bloom contribution |

Cinematic mode keeps the spectrum geometry and existing palettes, but intentionally changes edge coverage and halo appearance. Bloom thresholds, intensity, radius and the on/off control still apply. Anti-aliasing remains active when Bloom is disabled. It may increase rendering time and GPU/CPU memory cost; choose Classic for the original look or speed. The final frame, text, background gradient, encoding and color space remain SDR/RGBA8; this is not a native 10-bit or HDR render pipeline. The project and design preset formats retain their existing schema versions and now store an optional quality field. 

For reproducible CPU comparisons use `prism-quality-gallery output-directory` or the existing `prism-cli` with the additional `--cinematic` option. The full-window reference includes no Qt text or images. 19 portable regression tests passed, including the new precision, halo, alpha, and subpixel coverage checks. A six-frame 640×360 Classic CPU comparison matched v0.23 byte for byte using a synthetic audio signal and the Neon Circuit preset. DirectX 12 shader compilation, FP16 device rendering and GUI performance still require Windows validation.

## v0.23 export performance

- Reuse one host RGBA readback buffer per export renderer instead of allocating and zero-initializing a new buffer for each collected GPU frame.
- Cache the base image for fixed radial gradients or imported background images when all relevant inputs match. Animated gradients, changed colors, changed image identity or geometry invalidate/bypass the cache. Transparent exports retain the normal alpha path.
- FFmpeg raw-video writes use chunks up to 4 MiB with a bounded 8 MiB pending-write window instead of draining every 1 MiB. Frames remain ordered and each frame is fully drained before it is counted.
- Export status reports mean DSP, rendering/compositing (including GPU readback), pipe transfer time and total time through encoder finalization. These stages overlap; their means should not be added to estimate total export duration. Hover over a truncated status message for the full text.

For a repeatable A/B test, export the same project/clip/resolution/FPS/quality/codec/encoder twice. Close the app before each run. To disable the new export optimizations in the same executable, run from Command Prompt inside the portable directory:

```bat
set NECTRA_SPECTRUM_EXPORT_BASELINE=1
NectraSpectrum.exe
```

For optimized mode, start with the variable unset:

```bat
set NECTRA_SPECTRUM_EXPORT_BASELINE=
NectraSpectrum.exe
```

The diagnostic baseline disables the new cache/readback reuse and restores 1 MiB drain-per-chunk behavior. It is not a byte-for-byte rebuild of v0.22.2. Native direct-to-NVENC export is unchanged. The portable CPU unit tests cover cache invalidation and bounded pipe writes; Windows GUI smoke tests compare cached and uncached output pixels, and WARP/hardware GPU tests check readback equality and allocation reuse. Actual DirectX 12/Qt/FFmpeg throughput must be measured on Windows hardware. No measured 4K speedup is claimed yet.

## Development status

| Area | Status |
| --- | --- |
| Spectrum engine, palettes and motion | Implemented |
| 30/60 FPS editor preview | Implemented |
| DirectX 12 rendering and CPU fallback | Implemented |
| FFmpeg offline export and NVENC selection | Implemented |
| Timeline, project management and recovery | Implemented |
| Native direct-to-NVENC encoder | Experimental; disabled in standard builds |

The portable core regression suite includes 23 tests. RC1 validates exact clip frame counts while retaining the v0.29 output profiles, optional native encoder and previous optics, response and streaming export options. The Windows build workflow includes CTest and a packaged GUI smoke test. Real-world preview and export performance depend on hardware, visual complexity, output resolution and encoder settings.

### Roadmap

- **v0.22.2 (completed):** Nectra Spectrum branding across the executable, UI and distribution.
- **v0.23:** Reusable GPU host readback storage, static background cache, bounded batched FFmpeg writes and export-stage measurements.
- **v0.24:** Cinematic Bloom, subpixel anti-aliasing and ordered dithering.
- **v0.25:** Frequency-dependent response profiles and bounded transient emphasis.
- **v0.26:** Mapped readback composition, immediate frame publishing and queue-wait diagnostics.
- **v0.27:** Optical halos, prismatic bar highlights, 2.5D particles and colored echoes.
- **v0.28:** Experimental native H.264/HEVC/AV1, capability checks, registered-handle synchronization and verified stream-copy mux.
- **v0.29:** Personal design library, quick output profiles, project quick-save and shortcuts.
- **v1.0.0-RC1:** Exact clip frame counts, encoder completion validation, shutdown protection, packaging and release checks.
- **v1.0.0:** Pending Windows CI and hardware validation, bug fixes and final release.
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
