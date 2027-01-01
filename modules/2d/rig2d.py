"""SquareEyes 2D: deterministic 2-bone world-space IK and layered character rig."""
from __future__ import annotations
import math,json
from pathlib import Path
from bisect import bisect_right
BASE=Path(__file__).resolve().parent
def lerp(a,b,u):
 if isinstance(a,(list,tuple)):return [lerp(x,y,u) for x,y in zip(a,b)]
 return a+(b-a)*u
def track(keys,t,default=None):
 if not keys:return default
 if t<=keys[0][0]:return keys[0][1]
 if t>=keys[-1][0]:return keys[-1][1]
 n=bisect_right([k[0] for k in keys],t); a,b=keys[n-1],keys[n]
 u=(t-a[0])/(b[0]-a[0])
 mode=a[2] if len(a)>2 else 'smooth'
 if mode=='hold':return a[1]
 if mode=='smooth':u=u*u*(3-2*u)
 return lerp(a[1],b[1],u)
def add(a,b):return [a[0]+b[0],a[1]+b[1]]
def sub(a,b):return [a[0]-b[0],a[1]-b[1]]
def mag(a):return math.hypot(*a)
def rotate(p,r):
 c,s=math.cos(r),math.sin(r);return [c*p[0]-s*p[1],s*p[0]+c*p[1]]
def ik2(base,target,l1,l2,bend=1):
 """Analytic two segment IK. Clamps unreachable targets, returns actual miss distance."""
 if min(l1,l2)<=0:raise ValueError('bone lengths must be positive')
 dx,dy=sub(target,base);d=math.hypot(dx,dy)
 theta=math.atan2(dy,dx) if d>1e-9 else 0.
 dc=min(max(d,abs(l1-l2)+1e-7),l1+l2-1e-7)
 a=math.acos(max(-1,min(1,(l1*l1+dc*dc-l2*l2)/(2*l1*dc))))
 elbow=add(base,[l1*math.cos(theta+bend*a),l1*math.sin(theta+bend*a)])
 end=add(base,[dc*math.cos(theta),dc*math.sin(theta)])
 return {'base':list(base),'joint':elbow,'end':end,'target':list(target),'miss':mag(sub(end,target)),'lengths':[l1,l2]}
class RigLibrary:
 def __init__(self,root=None):
  self.root=Path(root or BASE/'assets'/'demo_characters')
  raw=json.loads((self.root/'parts.json').read_text());self.models={}
  for kind,parts in raw.items():
   body=next(a for a in parts if a['name'].endswith(' | body'))
   h=max(a['box'][3] for a in parts)-min(a['box'][1] for a in parts)
   roots={p['bone']:p['pivot'] for p in parts if p['bone'] in ('BODY','ARM_L','ARM_R','LEG_L','LEG_R')}
   self.models[kind]={'parts':parts,'h':h,'bounds':body['box'],'joints':roots}
  self.motion_lib=None
  try:
   import sys
   sys.path.insert(0,str(BASE/'assets'))
   from motion_runtime import load
   self.motion_lib=load(BASE/'assets'/'HarakatModel_2D.json.gz')
  except (ImportError,FileNotFoundError):pass
 def pose(self,a,t,prop_positions=None,sync=None):
  model=self.models[a['kind']];h=float(a['height']);s=h/model['h'];root=track(a['root'],t)
  tilt=math.radians(track(a.get('tilt'),t,0));squash=track(a.get('squash'),t,0)
  motion=None
  if self.motion_lib:
   for clip in a.get('motion',[]):
    if clip['start']<=t<clip['end']:
     from motion_runtime import gesture
     motion=gesture(self.motion_lib,clip['clip'],t-clip['start']);amp=clip.get('strength',.25)
     tilt+=math.radians(motion['body']*amp);squash+=motion['squash']*amp
     break
  if not -.3<squash<.4:raise ValueError('squash outside supported range')
  bodypivot=model['joints']['BODY']
  def world(p,body=True):
   # transform around body pivot, preserving torso attachment of all facial parts
   local=[p[0]*s,-p[1]*s];pv=[bodypivot[0]*s,-bodypivot[1]*s]
   q=sub(local,pv)
   if body:q=rotate([q[0]*(1+squash*.45),q[1]*(1-squash)],tilt)
   return add(root,add(pv,q))
  limbs={}
  for k in ['ARM_L','ARM_R','LEG_L','LEG_R']:
   b=world(model['joints'][k]);isarm=k.startswith('ARM')
   # targets are independent channels and in world coords, including planted feet.
   field={'ARM_L':'handL','ARM_R':'handR','LEG_L':'footL','LEG_R':'footR'}[k]
   sign=-1 if k.endswith('_L') else 1
   spec=a.get('targets',{}).get(field)
   if spec:
    target=track(spec,t)
   elif isarm:
    target=add(b,[sign*h*.09,h*.17])
   else:
    target=[b[0]+sign*h*.025,root[1]-3]
   for c in a.get('contacts',[]):
    if c['limb']==field and c['start']<=t<c['end']:
     if c['type']=='prop':
      target=add(prop_positions[c['prop']],c.get('offset',[0,0]))
     elif c['type']=='plant':target=c['target']
   if isarm:
    lens=a.get('arm_lengths',[.128,.13]);l1,l2=[h*v for v in lens]
   else:
    # leg bases differ substantially by original character. Derive rest reach from rig.
    d=abs(model['joints'][k][1]*s);l1,l2=d*.53+h*.012,d*.52+h*.012
   from native import solve
   limbs[field]=solve(b,target,l1,l2,sign if isarm else -sign)
  box=model['bounds'];corners=[world([x,z]) for x in [box[0],box[2]] for z in [box[1],box[3]]]
  bb=[min(p[0] for p in corners),min(p[1] for p in corners),max(p[0] for p in corners),max(p[1] for p in corners)]
  eyes=max(.08,track(a.get('eye'),t,1.0));mouth=track(a.get('mouth'),t,0)
  if motion is not None:eyes=min(eyes,max(.08,motion['eye']))
  if sync is not None:mouth=sync.get(a['id'],0)
  return {'id':a['id'],'kind':a['kind'],'root':root,'height':h,'scale':s,'tilt':tilt,'squash':squash,'bodypivot':bodypivot,'bounds':bb,'limbs':limbs,'eye':eyes,'mouth':mouth,'depth':a.get('depth',0),'brow':track(a.get('brow'),t,0),'look':track(a.get('look'),t,0)}
def camera_at(scene,t):
 return track(scene.get('camera'),t,[scene['width']/2,scene['height']/2,1])
def screen(p,cam,scene,depth=1):
 cx,cy,z=cam;return [(p[0]-cx)*z*depth+scene['width']/2,(p[1]-cy)*z*depth+scene['height']/2]
def overlap(a,b):
 return max(0,min(a[2],b[2])-max(a[0],b[0]))*max(0,min(a[3],b[3])-max(a[1],b[1]))
def props_at(scene,t):return {p['id']:track(p['position'],t) for p in scene.get('props',[])}
def frame(scene,t,lib=None,visemes=None):
 lib=lib or RigLibrary();props=props_at(scene,t)
 return {'t':t,'camera':camera_at(scene,t),'props':props,'actors':[lib.pose(a,t,props,visemes) for a in scene['actors']]}
