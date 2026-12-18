"""Software-generated elementary stream integration; this does NOT test NVENC hardware."""
import json
import pathlib
import subprocess
import sys
import tempfile

def run(args, **kwargs):
    return subprocess.run(args, check=True, capture_output=True, **kwargs).stdout

def probe(path, expected, codec):
    raw = run(["ffprobe", "-v", "error", "-count_frames", "-select_streams", "v:0",
               "-show_entries", "stream=codec_name,nb_read_frames", "-of", "json", str(path)])
    stream = json.loads(raw)["streams"][0]
    assert stream["codec_name"] == codec and int(stream["nb_read_frames"]) == expected, stream

def main():
    plan = str(pathlib.Path(sys.argv[1]).resolve())
    codecs = {
        "h264": ("libx264", "h264", ["-preset", "ultrafast", "-bf", "0"]),
        "hevc": ("libx265", "hevc", ["-preset", "ultrafast", "-x265-params", "pools=1:frame-threads=1:bframes=0:log-level=error"]),
        "av1": ("libaom-av1", "obu", ["-cpu-used", "8", "-lag-in-frames", "0", "-row-mt", "0"]),
    }
    base = ["ffmpeg", "-hide_banner", "-loglevel", "error", "-y"]
    fps, frames, duration = 60, 61, "1.005"
    with tempfile.TemporaryDirectory() as folder:
        d = pathlib.Path(folder)
        audio = d / "audio.wav"
        run(base + ["-f", "lavfi", "-i", "sine=frequency=440:sample_rate=48000", "-t", "2", str(audio)])
        for codec, (encoder, demux, opts) in codecs.items():
            for count in (2, frames):
                raw = d / f"{codec}-{count}.{demux}"
                run(base + ["-f", "lavfi", "-i", f"testsrc2=size=160x90:rate={fps}", "-frames:v", str(count),
                            "-c:v", encoder, "-threads", "2", "-g", "60"] + opts + ["-f", demux, str(raw)])
                if codec == "av1":
                    normalized = d / f"checked-{count}.obu"
                    run([plan, "obu", str(raw), str(normalized)])
                    raw = normalized
                for container in ("mp4", "mkv"):
                    lines = run([plan, "args", codec, container, str(fps)]).decode().splitlines()
                    pivot = lines.index("--")
                    path = d / f"{codec}-{count}.{container}"
                    audio_args = (["-map", "0:v:0", "-an"] if count == 2 else
                                  ["-ss", "0.1", "-t", duration, "-i", str(audio), "-map", "0:v:0", "-map", "1:a:0"])
                    log = run(base + ["-nostats", "-progress", "pipe:1"] + lines[:pivot] +
                              ["-i", str(raw)] + audio_args + lines[pivot+1:] + [str(path)])
                    run([plan, "check", str(count)], input=log)
                    probe(path, count, codec)
                    print(f"PASS: {codec} {container} {count} frames", flush=True)

if __name__ == "__main__":
    main()
