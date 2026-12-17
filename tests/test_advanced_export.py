"""Actual FFmpeg tests for alpha preservation and 10-bit outputs, no Qt/GPU needed."""
import json, pathlib, subprocess, sys, tempfile

def run(args):
    return subprocess.run(args, check=True, capture_output=True).stdout

def main():
    plan=str(pathlib.Path(sys.argv[1]).resolve())
    with tempfile.TemporaryDirectory() as tmp:
        tmp=pathlib.Path(tmp); w,h,fps,n=192,108,30,6
        # Explicit alpha bands and color with a partially transparent section.
        frame=bytes(v for y in range(h) for x in range(w)
                    for v in (220,40,100,0 if x<w//3 else 128 if x<2*w//3 else 255))
        src=tmp/'src.rgba'; src.write_bytes(frame*n)
        def encode(codec,container,index,depth,alpha,dest):
            args=run([plan,codec,"cpu",container,"12",str(index),str(depth),str(alpha)]).decode().splitlines()
            cmd=["ffmpeg","-v","error","-y","-f","rawvideo","-pixel_format","rgba","-video_size",f"{w}x{h}","-framerate",str(fps),"-i",str(src)]
            if codec!="png":
                cmd+=["-f","lavfi","-i","sine=frequency=440:sample_rate=48000","-map","0:v:0","-map","1:a:0","-t",str(n/fps)]
            run(cmd+args+["-frames:v",str(n),str(dest)])
        def probe(path):
            return json.loads(run(["ffprobe","-v","error","-count_frames","-show_streams","-of","json",str(path)]))["streams"]
        def rgba(path):
            return run(["ffmpeg","-v","error","-i",str(path),"-map","0:v:0","-frames:v","1","-f","rawvideo","-pix_fmt","rgba","-"])
        pattern=tmp/"frame_%06d.png"
        encode("png","mp4",0,8,1,pattern)
        frames=sorted(tmp.glob("frame_*.png"))
        assert len(frames)==n and frames[0].name=="frame_000000.png" and frames[-1].name=="frame_000005.png"
        assert all(rgba(p)==frame for p in frames),"PNG RGBA must be lossless"
        print("PASS PNG: 6 numbered frames, exact RGBA",flush=True)
        opaque=tmp/"opaque_%06d.png";encode("png","mp4",0,8,0,opaque)
        assert probe(tmp/"opaque_000000.png")[0]["pix_fmt"]=="rgb24"
        print("PASS PNG opaque RGB",flush=True)
        mov=tmp/"alpha.mov";encode("prores","mp4",0,8,1,mov)
        streams=probe(mov);v=streams[0];assert v["codec_name"]=="prores" and "yuva" in v["pix_fmt"] and int(v["nb_read_frames"])==n
        assert streams[1]["codec_name"]=="pcm_s24le"
        out=rgba(mov)
        for x,a in [(10,0),(w//2,128),(w-10,255)]:
            assert abs(out[(h//2*w+x)*4+3]-a)<=2,"ProRes decoded alpha"
        run(["ffmpeg","-v","error","-i",str(mov),"-f","null","-"])
        print("PASS ProRes 4444 MOV: decoded alpha bands, PCM audio",flush=True)
        opaque_mov=tmp/"opaque.mov";encode("prores","mp4",0,8,0,opaque_mov)
        assert "yuva" not in probe(opaque_mov)[0]["pix_fmt"]
        print("PASS ProRes opaque",flush=True)
        for codec in ("hevc","av1"):
            for fmt in ("mp4","mkv"):
                for i in range(2 if codec=="av1" else 1):
                    dest=tmp/f"{codec}-{i}.{fmt}";encode(codec,fmt,i,10,0,dest)
                    streams=probe(dest);v=streams[0]
                    assert v["codec_name"]==codec and v["pix_fmt"]=="yuv420p10le" and int(v["nb_read_frames"])==n,v
                    assert streams[1]["codec_name"]=="aac"
                    run(["ffmpeg","-v","error","-i",str(dest),"-f","null","-"])
                    print(f"PASS {codec} {fmt} 10-bit encoder candidate {i}",flush=True)
if __name__=="__main__":main()
