"""Optional decoded-AAC alignment QA; Python/numpy only used for testing."""
import numpy as np, subprocess, wave, json, sys
from pathlib import Path
d=Path(sys.argv[1])
with wave.open(str(d/"dialogue.wav")) as w:a=np.frombuffer(w.readframes(w.getnframes()),dtype='<i2').astype(float)
b=np.frombuffer(subprocess.check_output(['ffmpeg','-v','error','-i',str(d/'dialogue_final.mp4'),'-map','0:a:0','-f','s16le','-ac','1','-ar','48000','-']),dtype='<i2').astype(float)
size=1<<int((len(a)+len(b)-1).bit_length())
c=np.fft.irfft(np.fft.rfft(b,size)*np.conj(np.fft.rfft(a,size)),size)
lags=np.arange(-800,801);lag=int(lags[np.argmax(c[lags%size])])
start=max(0,-lag);end=min(len(a),len(b)-lag)
aa=a[start:end];bb=b[start+lag:end+lag];corr=float(np.dot(aa,bb)/(np.linalg.norm(aa)*np.linalg.norm(bb)))
result={'source_samples':len(a),'decoded_samples':len(b),'lag_samples':lag,'lag_ms':lag/48,'correlation':corr,'passed':bool(abs(lag)<480 and corr>.95)}
(d/'audio_qa.json').write_text(json.dumps(result,indent=2));print(result)
sys.exit(not result['passed'])
