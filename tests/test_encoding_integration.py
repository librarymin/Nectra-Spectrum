"""Run after building prism-encoding-plan; verifies actual FFmpeg output and decode.
Usage: python tests/test_encoding_integration.py /path/to/prism-encoding-plan
Requires FFmpeg with libx264/libx265/libsvtav1/libaom-av1 and ffprobe on PATH.
"""
import json
import pathlib
import subprocess
import sys
import tempfile

def run(cmd, **kw):
    return subprocess.run(cmd, check=True, capture_output=True, **kw)

def main():
    plan = str(pathlib.Path(sys.argv[1]).resolve())
    with tempfile.TemporaryDirectory() as tmp:
        tmp = pathlib.Path(tmp)
        raw = tmp / "frames.rgba"
        w, h, fps, count = 192, 108, 30, 12
        # Deterministic non-uniform RGBA source matching the Qt exporter input.
        raw.write_bytes(bytes(v for t in range(count) for y in range(h) for x in range(w)
                              for v in ((x+t*13)%256, (y*2+t*9)%256, (x+y+t*7)%256, 255)))
        for codec in ("h264", "hevc", "av1"):
            for container in ("mp4", "mkv"):
                for index in range(2 if codec == "av1" else 1):
                    opts = run([plan, codec, "cpu", container, "12", str(index)], text=True).stdout.splitlines()
                    dest = tmp / f"{codec}-{container}-{index}.{container}"
                    run(["ffmpeg", "-hide_banner", "-loglevel", "error", "-y",
                         "-f", "rawvideo", "-pixel_format", "rgba", "-video_size", f"{w}x{h}", "-framerate", str(fps),
                         "-i", str(raw), "-f", "lavfi", "-i", "sine=frequency=440:sample_rate=48000",
                         "-map", "0:v:0", "-map", "1:a:0", *opts, "-t", str(count/fps), str(dest)])
                    streams = json.loads(run(["ffprobe","-v","error","-count_frames","-show_streams","-of","json",str(dest)],text=True).stdout)["streams"]
                    video = next(s for s in streams if s["codec_type"] == "video")
                    audio = next(s for s in streams if s["codec_type"] == "audio")
                    assert video["codec_name"] == codec, video
                    assert video["width"] == w and video["height"] == h and int(video["nb_read_frames"]) == count, video
                    assert video["pix_fmt"] == "yuv420p" and audio["codec_name"] == "aac"
                    if codec == "hevc" and container == "mp4":
                        assert video["codec_tag_string"] == "hvc1", video
                    run(["ffmpeg", "-v", "error", "-i", str(dest), "-f", "null", "-"])
                    print(f"PASS {codec} {container} {opts[1]} {dest.stat().st_size} bytes; {count} decoded frames", flush=True)

if __name__ == "__main__":
    main()
