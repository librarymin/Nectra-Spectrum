# Nectra Spectrum v1.0.0-RC1 — validation

Status: **release candidate**, not yet a verified Windows production release.

## Completed in the Linux development environment

- Fresh C++20 compilation of the portable core and GPU stub.
- 23 portable unit/regression executables: all passed.
- FFmpeg integration:
  - 8 H.264/HEVC/AV1 CPU MP4/MKV combinations, confirmed decoded frame counts.
  - 10 additional alpha/10-bit combinations (PNG, ProRes, HEVC, AV1).
  - 12 native stream-copy mux cases using software-produced H.264/HEVC/AV1 streams (2 and 61 frames; MP4/MKV). This does not exercise NVENC.
  - 5 non-frame-aligned export cases (H.264, HEVC, AV1, ProRes and PNG): 61 of 61 frames for 1.005 seconds at 60 FPS; incomplete and short final progress rejected.
- Existing core rendering, optics and codec quality unchanged.
- CPU reference layer + bloom benchmark (238 primitives, 8 timed iterations, no Qt/DSP/encoding/disk):
  - 1920×1080: 21.78 ms/frame, 45.9 fps.
  - 3840×2160: 85.18 ms/frame, 11.7 fps.
  These are host-specific reference timings, **not** real application export speeds or evidence of a speedup over v0.29.

## Windows release gates (pending)

1. Upload the RC1 update files over v0.29 and run the existing Windows portable GitHub Actions workflow. It must pass CTest and deployed GUI smoke; the ZIP should contain the RC1 name.
2. Extract the artifact to a new folder. Run NectraSpectrum.exe; check preview at 30/60 FPS and verify local presets and old project files open.
3. With unsaved changes, close and exercise save, discard and cancel. Recover an older session and confirm the original recovery is not unintentionally discarded. Try closing while an export is active; the app must remain open.
4. Render the same representative audio clip twice at 1080p60 H.264 NVENC, then 4K60 AV1 NVENC on an RTX 4070 Ti SUPER. Record total time and device/renderer status. Ensure exact frame counts and audible synchronization.
5. Select a non-frame-aligned clip and confirm final output count with ffprobe (e.g. 1.005 seconds at 60 FPS -> 61 video frames). Test PNG transparency, 10-bit HEVC/AV1 and MOV ProRes as applicable.
6. Cancel during render and during finalization; verify no incomplete destination is published. Attempt missing audio, invalid output location and an already existing destination.
7. Optional native SDK build: execute Test-Native-NVENC.cmd and Test-Native-NVENC.cmd 3840 2160 60 on supported hardware. Standard builds use FFmpeg NVENC.
8. Only after Windows gates are satisfied, resolve issues and change RC1 to the final 1.0.0 release.

## Repeat software integration

Build the CMake targets prism-encoding-plan and prism-native-mux-plan; invoke:

    python tests/test_encoding_integration.py PATH_TO_ENCODING_PLAN
    python tests/test_advanced_export.py PATH_TO_ENCODING_PLAN
    python tests/test_native_mux.py PATH_TO_NATIVE_MUX_PLAN
    python tests/test_export_duration.py PATH_TO_ENCODING_PLAN PATH_TO_NATIVE_MUX_PLAN

Requires FFmpeg and ffprobe with appropriate CPU encoders.
