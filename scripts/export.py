"""Stream raw RGBA to FFmpeg, then publish only a validated complete movie."""
import argparse
import json
import math
import os
from pathlib import Path
import signal
import subprocess as sp
import sys
import tempfile

ROOT=Path(__file__).resolve().parents[1]
os.chdir(ROOT)


def render(args):
    w,h=map(int,args.size.split("x"))
    if not (64<=w<=7680 and 64<=h<=4320 and w%2==0 and h%2==0):
        raise ValueError("Use even dimensions in [64,7680] x [64,4320]")
    if not math.isfinite(args.time) or not math.isfinite(args.seconds):
        raise ValueError("Non-finite time")
    frames=round(args.seconds*args.fps)
    if not 2<=frames<=216000 or not 1<=args.fps<=120:
        raise ValueError("Invalid duration or frame rate")
    env=os.environ.copy()
    if args.cuda:
        env.update(MODE="CUDA",EH_CUDA="1")
    if args.preset and not args.preset.is_file():
        raise ValueError("Preset does not exist")
    target=args.output.resolve()
    if target.suffix.lower()!=".mp4" or not target.is_relative_to(ROOT/"outputs"):
        raise ValueError("Output must be an MP4 under outputs/")
    target.parent.mkdir(parents=True,exist_ok=True)
    if target.exists() and not args.replace:
        raise FileExistsError(f"{target} exists. Choose another name or use --replace.")
    env["EH_PRESET"]=str(args.preset or "")
    env["EH_PROGRESS"]=str(args.progress or "")
    config=f"{w} {h} {frames} {args.fps} {args.samples} {args.path} {args.time}\n"
    with tempfile.TemporaryDirectory(dir=target.parent,prefix=".render-") as temp:
        dest=Path(temp)/"movie.mp4"
        encode=["ffmpeg","-v","error","-nostdin","-f","rawvideo","-pix_fmt","rgba",
                "-s",args.size,"-framerate",str(args.fps),"-i","pipe:0"]
        if args.audio:
            encode+=["-i",str(args.audio),"-map","0:v","-map","1:a","-af","apad",
                     "-t",str(frames/args.fps),"-c:a","aac","-b:a","256k"]
        encode+=["-vf","vflip,scale=out_color_matrix=bt709:out_range=tv,format=yuv420p",
                 "-colorspace","bt709","-color_primaries","bt709","-color_trc","bt709",
                 "-c:v","libx264","-threads","10","-preset","fast","-crf","16","-movflags","+faststart",str(dest)]
        with sp.Popen(["bash","scripts/run.sh","--video"],stdin=sp.PIPE,stdout=sp.PIPE,env=env) as gpu:
            try:
                gpu.stdin.write(config.encode())
                gpu.stdin.close()
                with sp.Popen(encode,stdin=gpu.stdout) as ff:
                    gpu.stdout.close()
                    try:
                        code=ff.wait()
                        if code or gpu.wait():
                            raise RuntimeError("Renderer or encoder failed")
                    finally:
                        if ff.poll() is None:
                            ff.terminate()
            finally:
                if gpu.poll() is None:
                    gpu.terminate()
        info=json.loads(sp.check_output(["ffprobe","-v","error","-show_streams","-of","json",str(dest)]))
        v=info["streams"][0]
        if (v["width"],v["height"],int(v["nb_frames"]))!=(w,h,frames):
            raise RuntimeError("Incomplete output")
        if args.audio and not any(s["codec_type"]=="audio" for s in info["streams"]):
            raise RuntimeError("Missing soundtrack")
        if args.replace:
            dest.replace(target)
        else:
            os.link(dest,target)
        print(target)


if __name__=="__main__":
    ap=argparse.ArgumentParser()
    ap.add_argument("--size",default="1920x1080")
    ap.add_argument("--seconds",type=float,default=8)
    ap.add_argument("--fps",type=int,default=24)
    ap.add_argument("--time",type=float,default=0)
    ap.add_argument("--samples",type=int,default=1,choices=(1,4,9,16))
    ap.add_argument("--path",choices=("orbit","fixed","approach","plasma"),default="orbit")
    ap.add_argument("--output",type=Path,default=Path("outputs/export.mp4"))
    ap.add_argument("--audio",type=Path)
    ap.add_argument("--preset",type=Path)
    ap.add_argument("--progress",type=Path)
    ap.add_argument("--cuda",action="store_true")
    ap.add_argument("--replace",action="store_true")
    signal.signal(signal.SIGTERM,lambda *_:sys.exit(130))
    try:
        render(ap.parse_args())
    except (ValueError,RuntimeError,OSError,sp.SubprocessError) as error:
        sys.exit(str(error))
