"""FastReel 2D: real per-frame joint poses, deformable vector limbs, original layered art, camera and streamed MP4."""
from pathlib import Path
import sys,math,subprocess,json,time,argparse,functools
from PIL import Image,ImageDraw,ImageFilter
import numpy as np
from rig2d import RigLibrary,frame,track,screen
from fastsync2d import visemes
from quality2d import check
from foot_geometry import geometry as foot_geometry
BASE=Path(__file__).resolve().parent
styles={'APRICOT':('#F2A34F','#A55C37','#FBE1AE'),'BLUEBERRY':('#8179C3','#3C3C78','#C3B8F2'),'BANANA':('#EDB93D','#91601C','#FFF2C0'),'PEAR':('#9DBE50','#617F34','#DEE8AC'),'POMEGRANATE':('#D74D68','#9B324C','#FFF0D5')}
def ell(d,x,y,w,h,fill,outline=None,n=1): d.ellipse((x-w,y-h,x+w,y+h),fill,outline,n)
def rounded(d,xy,r,c,o=None,n=1):d.rounded_rectangle(xy,r,c,o,n)
@functools.lru_cache(maxsize=12)
def background(w,h):
 im=Image.new('RGB',(w,h));d=ImageDraw.Draw(im)
 a=(89,176,190);b=(243,235,177)
 for y in range(h):
  u=y/h;c=tuple(round(x*(1-u)+z*u) for x,z in zip(a,b));d.line((0,y,w,y),c)
 for x,y,r in [(135,295,240),(455,305,235),(820,292,250)]:ell(d,x,y,r,112,'#81B4A5')
 d.rectangle((0,342,w,h),fill='#8CBF92')
 d.polygon([(0,388),(w,371),(w,500),(0,514)],fill='#F0CB9B')
 # miniature wood garden pavilion and trees: a distinct layered illustration
 for x,y,k in [(140,350,.74),(822,354,.87)]:
  rounded(d,(x-12*k,y-155*k,x+12*k,y),8,'#866551')
  for dx,dy,r in [(-44,-155,54),(8,-199,65),(55,-147,55),(0,-135,52)]:ell(d,x+dx*k,y+dy*k,r*k,.75*r*k,'#478D71');ell(d,x+(dx-7)*k,y+(dy-12)*k,.8*r*k,.56*r*k,'#78BE91')
 # background gazebo
 x,y=510,339
 for xx in [x-77,x+77]:rounded(d,(xx-7,y-125,xx+7,y),4,'#AF7759')
 d.polygon([(x-108,y-123),(x,y-198),(x+108,y-123)],fill='#E17572')
 d.polygon([(x-90,y-130),(x,y-190),(x+20,y-176),(x-20,y-130)],fill='#F29987')
 rounded(d,(x-97,y-124,x+97,y-114),5,'#BE6958')
 rounded(d,(x-65,y-35,x+65,y-20),5,'#E2AD76')
 for q in range(12):
  xx=26+q*83; yy=505+(q%3)*7
  for a in range(4):d.line((xx+a*5,yy,xx+a*5-3,yy-11-a%2*4),fill='#57996D',width=3)
  ell(d,xx+18,yy-8,4,4,'#FFE7AD')
 # clouds
 for x,y in [(150,70),(400,49),(780,83)]:
  for dx,dy,r in [(-26,1,23),(0,-14,34),(34,3,24)]:ell(d,x+dx,y+dy,r,r*.61,'#F9F7E8')
 return im.convert('RGBA')
def draw_capsule(d,points,fill,outline,w):
 d.line(points,fill=outline,width=w+5,joint='curve')
 for p in points:ell(d,*p,(w+5)/2,(w+5)/2,outline)
 d.line(points,fill=fill,width=w,joint='curve')
 for p in points:ell(d,*p,w/2,w/2,fill)
def matrot(r,p):
 c,s=math.cos(r),math.sin(r);x,y=p
 return np.array([[c,-s,x-c*x+s*y],[s,c,y-s*x-c*y],[0,0,1]],float)
def matscale(sx,sy,p):
 x,y=p;return np.array([[sx,0,x*(1-sx)],[0,sy,y*(1-sy)],[0,0,1]],float)
class Studio:
 def __init__(self,scene):
  self.scene=scene;self.lib=RigLibrary()
  self.raw={p['im']:Image.open(self.lib.root/p['im']).convert('RGBA') for a in self.lib.models.values() for p in a['parts']}
 def art(self,im,p,part):
  name=part['bone'];s=p['scale'];root=p['root'];q=p['bodypivot'];bodyp=[q[0]*s,-q[1]*s]
  if name.startswith('ARM') or name.startswith('LEG'):return
  x0,z0,x1,z1=part['box'];src=self.raw[part['im']];w,h=src.size
  base=np.array([[(x1-x0)*s/w,0,x0*s],[0,(z1-z0)*s/h,-z1*s],[0,0,1]],float)
  pivot=[part['pivot'][0]*s,-part['pivot'][1]*s]
  local=np.eye(3)
  if name.startswith('EYE'):
   local=matscale(1,p['eye'],pivot)
   local[0,2]+=p['look']*s*.015
  if name.startswith('BROW'):local=matrot(math.radians(p['brow']*15),pivot)
  if name=='MOUTH':local=matscale(.85+.15*p['mouth'],.63+.65*p['mouth'],pivot)
  tr=np.array([[1,0,root[0]],[0,1,root[1]],[0,0,1]])@matrot(p['tilt'],bodyp)@matscale(1+p['squash']*.45,1-p['squash'],bodyp)@local@base
  corners=np.array([[0,w,w,0],[0,0,h,h],[1,1,1,1]]);v=tr@corners
  l=int(math.floor(v[0].min()))-1;u=int(math.floor(v[1].min()))-1;r=int(math.ceil(v[0].max()))+1;b=int(math.ceil(v[1].max()))+1
  if r<=l or b<=u:return
  inv=np.linalg.inv(tr)@np.array([[1,0,l],[0,1,u],[0,0,1]])
  layer=src.transform((r-l,b-u),Image.Transform.AFFINE,tuple(inv[:2].flatten()),Image.Resampling.BICUBIC)
  im.alpha_composite(layer,(l,u))
 def actor(self,im,p,debug=False):
  d=ImageDraw.Draw(im);color,out,glove=styles[p['kind']];h=p['height'];x,y=p['root']
  ell(d,x,y+4,h*.27,h*.047,'#AFB8A1')
  # legs are two connected bending segments with planted endpoints
  for name in ['footL','footR']:
   l=p['limbs'][name];g=foot_geometry(p,name);draw_capsule(d,[tuple(l[k]) for k in ('base','joint','end')],color,out,g['width'])
   ell(d,*g['shoe_outer'],out);ell(d,*g['shoe_inner'],color)
  # arms on rear layer, torso naturally occludes their shoulder roots
  for name in ['handL','handR']:
   l=p['limbs'][name];w=max(5,int(h*.047));draw_capsule(d,[tuple(l[k]) for k in ('base','joint','end')],color,out,w)
  for a in self.lib.models[p['kind']]['parts']:self.art(im,p,a)
  d=ImageDraw.Draw(im)
  # separate hand sprites/rounded glove shapes attached exactly to the solved wrist
  for name in ['handL','handR']:
   l=p['limbs'][name];ex,ey=l['end'];ell(d,ex,ey,h*.047,h*.044,glove,out,2)
   ell(d,ex+(-1 if name.endswith('L') else 1)*h*.034,ey-h*.016,h*.022,h*.023,glove,out,1)
  if debug:
   for l in p['limbs'].values():
    d.line([tuple(l[k]) for k in ('base','joint','end')],fill='#DE3153',width=2,joint='curve')
    for k in ('base','joint','end'):ell(d,*l[k],3,3,'#FFFFFF','#DA2858',1)
 def project(self,i,debug=False):
  sc=self.scene;w,h=sc['width'],sc['height'];t=i/sc['fps']
  v=visemes(sc.get('cues',[]),t) if sc.get('cues') else None;f=frame(sc,t,self.lib,v);cam=f['camera']
  # distant art follows a smaller fraction of camera motion; world layer full camera.
  z=cam[2];cx,cy=cam[:2];base=background(w,h)
  bgcam=[w/2+(cx-w/2)*.35,h/2+(cy-h/2)*.35,1+(z-1)*.35]
  def transform(im,c,fill):
   x,y,k=c;return im.transform((w,h),Image.Transform.AFFINE,(1/k,0,x-w/(2*k),0,1/k,y-h/(2*k)),Image.Resampling.BICUBIC,fillcolor=fill)
  bg=transform(base,bgcam,'#91C1A3')
  world=Image.new('RGBA',(w,h),(0,0,0,0))
  for p in sorted(f['actors'],key=lambda a:(a['depth'],a['root'][1])):self.actor(world,p,debug)
  d=ImageDraw.Draw(world)
  # render lantern prop with handle; behind foreground grip, in front of bodies
  for pp in sc.get('props',[]):
   x,y=f['props'][pp['id']];r=pp.get('radius',15)
   ell(d,x,y,r*1.30,r*1.35,'#FFE7A0')
   rounded(d,(x-r*.69,y-r*.75,x+r*.69,y+r*.76),5,'#F6BE55','#A76B36',2)
   rounded(d,(x-r*.45,y-r*.51,x+r*.45,y+r*.53),3,'#FFF0A0')
   d.arc((x-r*.45,y-r*1.1,x+r*.45,y-r*.42),180,360,fill='#8D6550',width=3)
   d.line((x-r*.74,y+r*.6,x+r*.74,y+r*.6),fill='#A76B36',width=4)
  # deliberate foreground hand over the prop to convey grip
  for a in sc['actors']:
   pp=next(p for p in f['actors'] if p['id']==a['id'])
   for c in a.get('contacts',[]):
    if c['type']=='prop' and c['start']<=t<c['end']:
     ex,ey=pp['limbs'][c['limb']]['end'];color,out,glove=styles[pp['kind']]
     ell(d,ex,ey,pp['height']*.046,pp['height']*.041,glove,out,2)
  bg.alpha_composite(transform(world,cam,(0,0,0,0)))
  return bg.convert('RGB'),f
_worker_studio=None
_worker_debug=False
def _start_worker(scene,debug):
 global _worker_studio,_worker_debug
 _worker_studio=Studio(scene);_worker_debug=debug
def _worker_frame(i):
 return _worker_studio.project(i,_worker_debug)[0].tobytes()
def render(scene,path,debug=False,workers=1):
 qa=check(scene)
 if not qa['passed']:raise ValueError('QA gate failed; run quality2d.py for report')
 s=Studio(scene);w,h=scene['width'],scene['height'];fps=scene['fps'];n=round(fps*scene['duration'])
 if w%2 or h%2:raise ValueError('H264 dimensions must be even')
 path=Path(path);path.parent.mkdir(parents=True,exist_ok=True)
 cmd=['ffmpeg','-y','-loglevel','error','-f','rawvideo','-pix_fmt','rgb24','-s',f'{w}x{h}','-r',str(fps),'-i','-','-an','-c:v','libx264','-crf','20','-preset','veryfast','-pix_fmt','yuv420p','-movflags','+faststart','-threads','4',str(path)]
 start=time.perf_counter();p=subprocess.Popen(cmd,stdin=subprocess.PIPE)
 if workers>1:
  from concurrent.futures import ProcessPoolExecutor
  with ProcessPoolExecutor(max_workers=workers,initializer=_start_worker,initargs=(scene,debug)) as ex:
   # bounded ordered windows: avoids buffering the entire animation in RAM.
   for off in range(0,n,workers*2):
    jobs=[ex.submit(_worker_frame,i) for i in range(off,min(n,off+workers*2))]
    for job in jobs:p.stdin.write(job.result())
 else:
  for i in range(n):
   im,_=s.project(i,debug);p.stdin.write(im.tobytes())
 p.stdin.close()
 if p.wait()!=0:raise RuntimeError('ffmpeg error')
 elapsed=time.perf_counter()-start
 subprocess.run(['ffmpeg','-v','error','-i',str(path),'-f','null','-'],check=True)
 probe=json.loads(subprocess.check_output(['ffprobe','-v','error','-count_frames','-show_entries','stream=codec_type,width,height,avg_frame_rate,nb_read_frames,duration','-of','json',str(path)]))
 assert int(probe['streams'][0]['nb_read_frames'])==n
 return {'frames':n,'elapsed_s':round(elapsed,3),'render_fps':round(n/elapsed,2),'workers':workers,'decode_verified':True,'probe':probe,'qa':{k:v for k,v in qa.items() if k!='errors'}}
def command():
 p=argparse.ArgumentParser();p.add_argument('project');p.add_argument('--out',required=True);p.add_argument('--debug',action='store_true');p.add_argument('--report');p.add_argument('--workers',type=int,default=1);args=p.parse_args()
 s=json.loads(Path(args.project).read_text());r=render(s,args.out,args.debug,max(1,min(args.workers,8)));print(json.dumps(r,indent=2))
 if args.report:Path(args.report).write_text(json.dumps(r,indent=2))
if __name__=='__main__':command()
