"""Integrated launcher: SquareEyes2D + FastSync2D + FastReel2D.
Local source audio only. No account, external API, or generative music downloads.
"""
import argparse,json,subprocess,sys
from pathlib import Path
from rig2d import RigLibrary,frame
from quality2d import check
from render2d import render
from fastsync2d import validate
from make_editor import export
def project(p):return json.loads(Path(p).read_text())
def mux(video,audio,out,duration):
 # Local supplied audio only. Do not stretch dialogue/audio. Pad short audio with silence.
 audio=Path(audio)
 if not audio.is_file():raise ValueError("Audio must be an existing local, authorized file.")
 subprocess.run(['ffmpeg','-y','-v','error','-i',str(video),'-i',str(audio),'-map','0:v:0','-map','1:a:0','-c:v','copy','-c:a','aac','-b:a','160k','-af','apad','-t',str(duration),'-movflags','+faststart',str(out)],check=True)
 subprocess.run(['ffmpeg','-v','error','-i',str(out),'-f','null','-'],check=True)
def main():
 p=argparse.ArgumentParser(description='Квадрат кўзлар — 2D Studio');sp=p.add_subparsers(dest='cmd',required=True)
 for k in ['qa','pose','editor','pipeline']:
  q=sp.add_parser(k);q.add_argument('project')
  if k=='pose':q.add_argument('--time',type=float,default=0)
  if k in ['editor','pipeline']:q.add_argument('--out',required=True)
  if k=='pipeline':q.add_argument('--workers',type=int,default=2);q.add_argument('--audio')
 q=sp.add_parser('svg-import');q.add_argument('source');q.add_argument('--map',required=True);q.add_argument('--out',required=True);q.add_argument('--manifest',required=True);q.add_argument('--duration',type=float,default=1.)
 q=sp.add_parser('svg-export');q.add_argument('source');q.add_argument('--out',required=True)
 q=sp.add_parser('svg-rig');q.add_argument('source');q.add_argument('--spec',required=True);q.add_argument('--out',required=True)
 q=sp.add_parser('svg-editor')
 for k in ['charai-check','charai-render']:
  q=sp.add_parser(k);q.add_argument('source');q.add_argument('--fps',type=int,default=24);q.add_argument('--width',type=int,default=1280);q.add_argument('--height',type=int,default=720)
  if k=='charai-render':q.add_argument('--out',required=True);q.add_argument('--background',default='F2E8D7');q.add_argument('--audio')
 a=p.parse_args()
 if a.cmd=='svg-import':
  from adapters.svg_live2d_bridge import write_project
  print(json.dumps(write_project(a.source,project(a.map),a.out,a.manifest,duration=a.duration),ensure_ascii=False,indent=2));return 0
 if a.cmd=='svg-export':
  from adapters.svg_live2d_bridge import export_source
  export_source(a.source,a.out);return 0
 if a.cmd=='svg-rig':
  from adapters.svg_live2d_bridge import authored_rig
  print(json.dumps(authored_rig(a.source,project(a.spec),a.out),indent=2));return 0
 if a.cmd=='svg-editor':
  print(Path(__file__).resolve().parent/'vendor/svg-live2d/editor.html');return 0
 if a.cmd in ['charai-check','charai-render']:
  from charai2d import check_charai,render_charai
  if a.cmd=='charai-check':r=check_charai(a.source,a.fps,a.width,a.height)
  else:
   if a.audio:
    import tempfile
    if Path(a.out).exists():raise FileExistsError('use a new output')
    with tempfile.TemporaryDirectory(prefix='charai_audio_') as tmp:
     video=Path(tmp)/'silent.mp4';r=render_charai(a.source,video,a.fps,a.width,a.height,a.background)
     mux(video,a.audio,a.out,r['frames']/a.fps);r['audio']='local supplied audio muxed, not verified lip-sync'
   else:r=render_charai(a.source,a.out,a.fps,a.width,a.height,a.background)
  print(json.dumps(r,indent=2));return 0
 s=project(a.project)
 if a.cmd=='qa':
  r=check(s);print(json.dumps(r,indent=2));return 0 if r['passed'] else 1
 if a.cmd=='pose':print(json.dumps(frame(s,a.time),indent=2));return 0
 if a.cmd=='editor':export(s,a.out);return 0
 out=Path(a.out);out.mkdir(parents=True,exist_ok=True)
 q=check(s);(out/'qa.json').write_text(json.dumps(q,indent=2))
 if not q['passed']:print('QUALITY GATE FAILED — see qa.json');return 1
 (out/'sync.json').write_text(json.dumps({'cue_count':len(s.get('cues',[])),'errors':validate(s.get('cues',[]),{a['id'] for a in s['actors']}),'bpm':s.get('bpm',120),'note':'explicit editor cues; not ASR'},indent=2))
 r=render(s,out/'preview.mp4',workers=max(1,min(a.workers,8)));(out/'render.json').write_text(json.dumps(r,indent=2))
 export(s,out/'studio.html')
 if a.audio:mux(out/'preview.mp4',a.audio,out/'final_audio.mp4',round(s['duration']*s['fps'])/s['fps'])
 print(json.dumps(r,indent=2));return 0
if __name__=='__main__':raise SystemExit(main())
