"""Multi-shot assembly: fixed aspect ratio/fps, hard cuts or frame-quantized crossfades; local audio optional."""
import argparse,json,subprocess,tempfile
from pathlib import Path
from render2d import render
from quality2d import check
from studio2d import mux
from charai2d import check_charai,render_charai
def run(manifest,out,workers):
 manifest=Path(manifest);m=json.loads(manifest.read_text());shots=m['shots'];out=Path(out).resolve()
 if not shots:raise ValueError('empty shot list')
 scenes=[];backends=[]
 for x in shots:
  backend=x.get('backend','squareeyes');backends.append(backend)
  if backend=='squareeyes':scenes.append(json.loads((manifest.parent/x['project']).read_text()))
  elif backend=='charai':
   source=(manifest.parent/x['project']).resolve()
   q=check_charai(source,x.get('fps',24),x.get('width',1280),x.get('height',720))
   scenes.append({**q,'source':source,'duration':q['frames']/q['fps']})
  else:raise ValueError('unsupported backend '+str(backend))
 fmt=(scenes[0]['width'],scenes[0]['height'],scenes[0]['fps']);fps=fmt[2]
 for i,s in enumerate(scenes):
  if (s['width'],s['height'],s['fps'])!=fmt:raise ValueError('inconsistent shot aspect/size/fps')
  if backends[i]=='squareeyes' and not check(s)['passed']:raise ValueError('shot QA failed')
 # User disk: all intermediates live in temporary directory.
 with tempfile.TemporaryDirectory(prefix='toon2d_') as tmp:
  t=Path(tmp);parts=[]
  for i,s in enumerate(scenes):
   p=t/f'{i:03d}.mp4'
   if backends[i]=='charai':render_charai(s['source'],p,s['fps'],s['width'],s['height'],shots[i].get('background','F2E8D7'))
   else:render(s,p,workers=workers)
   parts.append(p)
  cmd=['ffmpeg','-y','-v','error','-filter_complex_threads','1']
  for p in parts:cmd+=['-i',str(p)]
  filters=[f'[{i}:v]settb=AVTB,setsar=1[v{i}]' for i in range(len(shots))]
  prev='v0';n=round(scenes[0]['duration']*fps)
  for i in range(1,len(shots)):
   tr=shots[i].get('transition',{'kind':'cut'});k=tr.get('kind','cut');n2=round(scenes[i]['duration']*fps)
   name=f'm{i}'
   if k=='crossfade':
    fade=round(tr.get('seconds',.25)*fps)
    if not 1<=fade<min(n,n2):raise ValueError('invalid transition length')
    filters.append(f'[{prev}][v{i}]xfade=transition=fade:duration={fade/fps:.9f}:offset={(n-fade)/fps:.9f}[{name}]');n+=n2-fade
   elif k=='cut':
    filters.append(f'[{prev}][v{i}]concat=n=2:v=1:a=0[{name}]');n+=n2
   else:raise ValueError('transition must be cut or crossfade')
   prev=name
  vid=t/'joined.mp4' if m.get('audio') else out;out.parent.mkdir(parents=True,exist_ok=True)
  cmd+=['-filter_complex',';'.join(filters),'-map',f'[{prev}]','-r',str(fps),'-frames:v',str(n),'-c:v','libx264','-preset','veryfast','-crf','20','-pix_fmt','yuv420p','-movflags','+faststart',str(vid)]
  subprocess.run(cmd,check=True)
  if m.get('audio'):mux(vid,manifest.parent/m['audio'],out,n/fps)
 probe=json.loads(subprocess.check_output(['ffprobe','-v','error','-count_frames','-show_entries','stream=codec_type,width,height,avg_frame_rate,nb_read_frames,duration','-of','json',str(out)]))
 if int(probe['streams'][0]['nb_read_frames'])!=n:raise ValueError('final frame count mismatch')
 subprocess.run(['ffmpeg','-v','error','-i',str(out),'-f','null','-'],check=True)
 return {'shots':len(shots),'backends':backends,'frames':n,'duration':n/fps,'width':fmt[0],'height':fmt[1],'fps':fps,'decode_verified':True,'probe':probe}
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('manifest');p.add_argument('--out',required=True);p.add_argument('--workers',type=int,default=2);p.add_argument('--report');a=p.parse_args();r=run(a.manifest,a.out,max(1,min(a.workers,8)));print(json.dumps(r,indent=2)); 
 if a.report:Path(a.report).write_text(json.dumps(r,indent=2))
