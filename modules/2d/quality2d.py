"""QA gates: check every actual sampled pose; AABB is a conservative candidate, not mesh collision."""
import json,math
from pathlib import Path
from rig2d import RigLibrary,frame,screen,overlap,mag,sub
from fastsync2d import visemes,validate
from foot_geometry import floor_report
def check(scene,lib=None):
 lib=lib or RigLibrary();fps=scene['fps'];ids={a['id'] for a in scene['actors']};errors=[];maxima={'ik_contact_error_px':0.,'planted_foot_error_px':0.,'bone_length_error_px':0.};poses=0
 for e in validate(scene.get('cues',[]),ids):errors.append({'kind':'sync','detail':e})
 def err(kind,i,who,detail):
  if len(errors)<250:errors.append({'kind':kind,'frame':i,'actor':who,'detail':detail})
 for i in range(round(scene['duration']*fps)):
  t=i/fps; v=visemes(scene.get('cues',[]),t) if scene.get('cues') else None
  f=frame(scene,t,lib,v);pmap={a['id']:a for a in f['actors']}
  for a in scene['actors']:
   p=pmap[a['id']];poses+=1
   for name,l in p['limbs'].items():
    lengths=[mag(sub(l['joint'],l['base'])),mag(sub(l['end'],l['joint']))]
    maxima['bone_length_error_px']=max(maxima['bone_length_error_px'],max(abs(x-y) for x,y in zip(lengths,l['lengths'])))
    if l['miss']>scene.get('ik_tolerance',1.5):err('unreachable_target',i,a['id'],name+' miss '+str(round(l['miss'],2)))
   for c in a.get('contacts',[]):
    if c['start']<=t<c['end']:
     l=p['limbs'][c['limb']];miss=mag(sub(l['end'],l['target']))
     key='planted_foot_error_px' if c['type']=='plant' else 'ik_contact_error_px'
     maxima[key]=max(maxima[key],miss)
     if miss>scene.get('contact_tolerance',.75):err('contact_miss',i,a['id'],c['limb']+' '+str(round(miss,2)))
   # Bounds include all limb endpoints and conservative sprite extents.
   box=p['bounds'];corners=[[box[0],box[1]],[box[2],box[3]]]
   pts=corners+[l[k] for l in p['limbs'].values() for k in ('base','joint','end')]
   if a.get('keep_in_frame',True):
    for pt in pts:
     x,y=screen(pt,f['camera'],scene)
     if not 8<=x<=scene['width']-8 or not 8<=y<=scene['height']-8:
      err('camera_clipping',i,a['id'],str([round(x,1),round(y,1)]));break
   for ob in scene.get('obstacles',[]):
    if a['id'] not in ob.get('allow',[]) and overlap(box,ob['bounds'])>scene.get('collision_tolerance',60):
     err('obstacle_overlap',i,a['id'],ob['id'])
  for j,a in enumerate(f['actors']):
   for b in f['actors'][j+1:]:
    if a['depth']==b['depth'] and overlap(a['bounds'],b['bounds'])>scene.get('collision_tolerance',60):
     err('body_overlap',i,a['id'],b['id'])
  if v is not None:
   for a in f['actors']:
    if a['id'] not in v and abs(a['mouth'])>1e-8:err('mouth_owner',i,a['id'],'listener moving mouth')
 counts={}
 for e in errors:counts[e['kind']]=counts.get(e['kind'],0)+1
 floor=floor_report(scene,lib)
 for kind,n in floor.get('counts',{}).items():counts[kind]=counts.get(kind,0)+n
 errors.extend(floor.get('errors',[])[:max(0,250-len(errors))])
 return {'passed':not errors and floor['passed'],'floor':{k:v for k,v in floor.items() if k!='errors'},'frames':round(scene['duration']*fps),'actor_poses':poses,'maxima':maxima,'error_count_capped':len(errors),'counts':counts,'errors':errors,'scope':'Analytic IK error, 2D body AABB candidates, obstacle boxes, endpoint framing, cue ownership; mesh/alpha intersection and aesthetic quality still require review.'}
if __name__=='__main__':
 import argparse
 p=argparse.ArgumentParser();p.add_argument('project');p.add_argument('--json');a=p.parse_args();r=check(json.loads(Path(a.project).read_text()))
 print(json.dumps({k:v for k,v in r.items() if k!='errors'},indent=2))
 if a.json:Path(a.json).write_text(json.dumps(r,indent=2))
 raise SystemExit(not r['passed'])
