"""FastReel native CharAI optional backend, no external soundtrack or model."""
import json,subprocess,tempfile,math,re,time
from pathlib import Path
BASE=Path(__file__).resolve().parent
CLI=BASE/'integrations/charai/cli.cjs'
def check_charai(scene, fps=24, width=1280,height=720):
    if not isinstance(fps,int) or not 1<=fps<=60:raise ValueError('fps must be integer 1–60')
    if not isinstance(width,int) or not isinstance(height,int) or width<=0 or height<=0 or width%2 or height%2 or width*9!=height*16:raise ValueError('CharAI backend requires positive even 16:9 dimensions')
    r=json.loads(subprocess.check_output(['node',str(CLI),'check',str(Path(scene).resolve())],text=True,timeout=60))
    n=math.ceil(r['duration']*fps)
    if not 1<=n<=1800:raise ValueError('CharAI shot is limited to 1800 frames; split longer projects')
    return dict(r,frames=n,fps=fps,width=width,height=height,backend='charai',scope='Native script diagnostics; no physical collision or lip-sync accuracy certification')
def render_charai(scene,out,fps=24,width=1280,height=720,background='F2E8D7'):
    q=check_charai(scene,fps,width,height)
    if not re.fullmatch(r'[0-9a-fA-F]{6}',background):raise ValueError('background must be hex RGB')
    out=Path(out).resolve()
    if out.exists():raise FileExistsError('use a new output file')
    out.parent.mkdir(parents=True,exist_ok=True);start=time.perf_counter()
    with tempfile.TemporaryDirectory(prefix='charai2d_') as tmp:
        t=Path(tmp);f=t/'frames';v=t/'render.mp4'
        r=json.loads(subprocess.check_output(['node',str(CLI),'frames',str(Path(scene).resolve()),str(f),str(fps)],text=True,timeout=180))
        if r['frames']!=q['frames']:raise ValueError('native frame count mismatch')
        subprocess.run(['ffmpeg','-v','error','-filter_complex_threads','1','-f','lavfi','-i',f'color=c=0x{background}:s={width}x{height}:r={fps}',
          '-framerate',str(fps),'-c:v','librsvg','-width',str(width),'-height',str(height),'-i',str(f/'frame_%05d.svg'),
          '-filter_complex','[0:v][1:v]overlay=shortest=1,format=yuv420p[v]','-map','[v]','-frames:v',str(q['frames']),
          '-c:v','libx264','-threads','4','-preset','veryfast','-crf','20','-movflags','+faststart','-an',str(v)],check=True,timeout=300)
        probe=json.loads(subprocess.check_output(['ffprobe','-v','error','-count_frames','-show_entries','stream=codec_type,width,height,avg_frame_rate,nb_read_frames,duration','-of','json',str(v)],text=True))
        st=probe['streams'][0]
        if (int(st['nb_read_frames']),st['width'],st['height'])!=(q['frames'],width,height):raise ValueError('MP4 verification failed')
        subprocess.run(['ffmpeg','-v','error','-i',str(v),'-f','null','-'],check=True,timeout=180)
        # Output only after verification, never overwrite existing.
        with v.open('rb') as i,out.open('xb') as o:
            import shutil
            shutil.copyfileobj(i,o)
    return dict(q,probe=probe,decode_verified=True,elapsed_s=round(time.perf_counter()-start,3),audio='silent, optional authorized audio via studio2d mux')
