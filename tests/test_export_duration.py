"""Validate RC1's input-scoped audio trim and final progress count with real FFmpeg.
Run: python tests/test_export_duration.py prism-encoding-plan prism-native-mux-plan
No GPU or Qt required.
"""
import json, pathlib, subprocess, sys, tempfile

def run(cmd, **kw):
    return subprocess.run(cmd, check=True, capture_output=True, timeout=120, **kw).stdout

def main():
    plan, check = (str(pathlib.Path(p).resolve()) for p in sys.argv[1:3])
    base = ["ffmpeg","-hide_banner","-loglevel","error","-y"]
    with tempfile.TemporaryDirectory() as d:
        folder = pathlib.Path(d)
        raw, audio = folder/"frames.rgba", folder/"audio.wav"
        w,h,fps,count = 160,90,60,61
        raw.write_bytes(bytes([100,80,160,255])*(w*h*count))
        run(base+["-f","lavfi","-i","sine=frequency=440:sample_rate=48000","-t","2",str(audio)])
        for codec,fmt in [("h264","mp4"),("hevc","mkv"),("av1","mp4"),("prores","mov"),("png","png")]:
            opts=run([plan,codec,"cpu",fmt,"12","0"]).decode().splitlines()
            output=folder/("frame_%06d.png" if codec=="png" else f"{codec}.{fmt}")
            cmd=base+["-nostats","-progress","pipe:1","-f","rawvideo","-pixel_format","rgba","-video_size",f"{w}x{h}","-framerate",str(fps),"-i",str(raw)]
            if codec!="png":
                cmd+=["-ss","0.1","-t","1.005","-i",str(audio),"-map","0:v:0","-map","1:a:0"]
            log=run(cmd+opts+["-threads","2",str(output)])
            run([check,"check",str(count)],input=log)
            if codec=="png":
                assert len(list(folder.glob("frame_*.png")))==count
            else:
                info=json.loads(run(["ffprobe","-v","error","-count_frames","-show_streams","-of","json",str(output)]))["streams"]
                v=next(s for s in info if s["codec_type"]=="video")
                a=next(s for s in info if s["codec_type"]=="audio")
                assert int(v["nb_read_frames"])==count and v["codec_name"]==codec, v
                if "duration" in a:
                    assert abs(float(a["duration"])-1.005)<.06,a
            print(f"PASS {codec} {fmt}: {count} frames; verified FFmpeg completion",flush=True)
        # Ensure incomplete or wrong final count is rejected.
        for bad in [b"frame=61\nprogress=continue\n",b"frame=60\nprogress=end\n"]:
            assert subprocess.run([check,"check","61"],input=bad,capture_output=True).returncode!=0
        print("PASS incomplete and short progress logs rejected",flush=True)
if __name__=="__main__":main()
