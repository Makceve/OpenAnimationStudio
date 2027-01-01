"""Scale the complete project to a new resolution, keeping aspect and world contact geometry."""
import json,copy,argparse,math
from pathlib import Path
def resize(s,w,h):
 if w<=0 or h<=0 or w%2 or h%2:raise ValueError('positive even dimensions required')
 if abs(w/s['width']-h/s['height'])>1e-6:raise ValueError('aspect changes require explicit camera restaging; no stretch or blurred borders')
 k=w/s['width'];r=copy.deepcopy(s)
 def xy(v):return [x*k for x in v]
 def keys(a):return [[q[0],xy(q[1]),*q[2:]] for q in a]
 r['width'],r['height']=w,h
 r['camera']=[[q[0],[q[1][0]*k,q[1][1]*k,q[1][2]],*q[2:]] for q in r.get('camera',[])]
 for a in r['actors']:
  a['height']*=k;a['root']=keys(a['root'])
  for l,v in list(a.get('targets',{}).items()):a['targets'][l]=keys(v)
  for c in a.get('contacts',[]):
   if 'target'in c:c['target']=xy(c['target'])
   if 'offset'in c:c['offset']=xy(c['offset'])
 for p in r.get('props',[]):
  p['position']=keys(p['position'])
  if 'radius'in p:p['radius']*=k
 for o in r.get('obstacles',[]):o['bounds']=xy(o['bounds'])
 for q in ['ik_tolerance','contact_tolerance']:
  if q in r:r[q]*=k
 if 'collision_tolerance' in r:r['collision_tolerance']*=k*k
 return r
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('project');p.add_argument('--width',type=int,required=True);p.add_argument('--height',type=int,required=True);p.add_argument('--out',required=True);a=p.parse_args();s=resize(json.loads(Path(a.project).read_text()),a.width,a.height);Path(a.out).write_text(json.dumps(s,indent=2))
