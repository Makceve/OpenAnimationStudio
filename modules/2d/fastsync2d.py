"""FastSync 2D: source-owned viseme cues and beat grid, not invented diarization."""
import argparse,json,math,wave
from pathlib import Path
def validate(cues,actor_ids):
 errors=[]
 sorted_c=sorted(cues,key=lambda c:c['start'])
 for c in sorted_c:
  if c['actor'] not in actor_ids:errors.append('unknown speaker '+c['actor'])
  if not c['start']<c['end']:errors.append('bad cue interval')
  if c.get('viseme','rest') not in ['rest','A','E','O','M','U','F']:errors.append('unknown viseme')
 for a,b in zip(sorted_c,sorted_c[1:]):
  if b['start']<a['end']-1e-7:errors.append('overlapping speaker cues')
 return errors
def visemes(cues,t):
 # exact active speaker only, mouth stays neutral on listeners.
 for c in cues:
  if c['start']<=t<c['end']:
   q={'rest':0,'M':.06,'A':1,'E':.64,'O':.82,'U':.42,'F':.23}
   v=q[c.get('viseme','rest')]
   env=min(1,(t-c['start'])/.035,(c['end']-t)/.035)
   return {c['actor']:v*max(0,env)}
 return {}
def snap(t,bpm,start=0,limit=.12,fps=24):
 beat=60/bpm;s=start+round((t-start)/beat)*beat
 return round(s*fps)/fps if abs(s-t)<=limit else t
def command():
 p=argparse.ArgumentParser();p.add_argument('project');p.add_argument('--out');a=p.parse_args()
 s=json.loads(Path(a.project).read_text());cs=s.get('cues',[]);e=validate(cs,{x['id'] for x in s['actors']})
 out={'errors':e,'cue_count':len(cs),'beat_grid':[round(i*60/s.get('bpm',120),5) for i in range(math.ceil(s['duration']*s.get('bpm',120)/60))],'note':'timings supplied by editor; no automatic ASR or acoustic pronunciation verification'}
 print(json.dumps(out,indent=2)); 
 if a.out:Path(a.out).write_text(json.dumps(out,indent=2))
 raise SystemExit(bool(e))
if __name__=='__main__':command()
