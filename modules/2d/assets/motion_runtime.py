"""Read compressed model and sample authored or procedural poses; no third-party dependencies."""
import gzip,json,math
from bisect import bisect_right
from pathlib import Path
def load(path=None):
 p=Path(path or Path(__file__).with_name("HarakatModel_2D.json.gz"));return json.loads(gzip.decompress(p.read_bytes()))
def _interp(a,b,t,quat=False):
 if quat and sum(a[i]*b[i] for i in range(3,7))<0:b=b[:3]+[-x for x in b[3:7]]+b[7:]
 v=[x+(y-x)*t for x,y in zip(a,b)]
 if quat:
  d=math.sqrt(sum(x*x for x in v[3:7]));v[3:7]=[x/d for x in v[3:7]]
 return v
def _eval(keys,t,quat=False,smooth=False):
 if t<=keys[0][0]:return keys[0][1]
 if t>=keys[-1][0]:return keys[-1][1]
 j=bisect_right([x[0] for x in keys],t)
 a,b=keys[j-1],keys[j];u=(t-a[0])/(b[0]-a[0])
 if smooth:u=u*u*(3-2*u)
 return _interp(a[1],b[1],u,quat)
def authored(model,character,t):
 c=model['authored']['clips'][character];f=t*model['authored']['fps']
 return {n:_eval(k,f,quat=True) for n,k in c['bones'].items()}
def gesture(model,name,t):
 c=model['gestures']['clips'][name]
 return dict(zip(model['gestures']['channels'],_eval(c['keys'],t,smooth=True)))
