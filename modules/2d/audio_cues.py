"""Find transient/audible onset candidates on local source audio only; no ASR/diarization."""
import subprocess,numpy as np,math,json,argparse
from pathlib import Path
def onsets(audio,hop=.01):
 p=Path(audio)
 if not p.is_file():raise ValueError('existing local audio required')
 b=subprocess.check_output(['ffmpeg','-v','error','-i',str(p),'-vn','-f','f32le','-ac','1','-ar','8000','-']);x=np.frombuffer(b,dtype=np.float32)
 if len(x)<800: return {'onsets_s':[],'duration_s':len(x)/8000}
 n=round(hop*8000);cut=x[:len(x)//n*n];rms=np.sqrt(np.mean(cut.reshape(-1,n)**2,axis=1))
 base=np.median(rms);flux=np.maximum(0,np.diff(rms,prepend=0));thr=max(.012,np.median(flux)+4*np.median(np.abs(flux-np.median(flux))),base*.30)
 inds=[];last=-10000
 for i,v in enumerate(flux):
  if v>thr and i-last>=8 and v>=max(flux[max(0,i-1):i+2]):
   inds.append(round(i*n/8000,3));last=i
 return {'onsets_s':inds,'duration_s':len(x)/8000,'threshold':float(thr),'scope':'transient candidates, not verified beats or speech phonemes'}
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('audio');p.add_argument('--out');a=p.parse_args();r=onsets(a.audio);print(json.dumps(r,indent=2))
 if a.out:Path(a.out).write_text(json.dumps(r,indent=2))
