"""Optional QA only (Python, numpy, ffmpeg), not required in native production.
Checks real rendered subtitle-mask pixels at every frame and the decoded MP4.
"""
import csv, json, pathlib, subprocess, sys
import numpy as np
d=pathlib.Path(sys.argv[1])
meta=json.loads((d/'timeline.json').read_text())
w,h,fps,n=(meta[k] for k in ('width','height','fps','frames'))
rows=list(csv.DictReader((d/'expected.csv').open()))
crop_y=int(h*.69)//2*2;crop_h=h-crop_y
# For final output and raw mask, use full resolution and same crop.
crop=f'crop={w}:{crop_h}:0:{crop_y}'
ass=f'ass={d}/captions.ass'
args=['ffmpeg','-v','error','-threads','2','-filter_threads','1']
mask=subprocess.Popen(args+['-f','lavfi','-i',f'color=black:s={w}x{h}:r={fps}', '-vf',f'{ass},{crop}','-frames:v',str(n),'-f','rawvideo','-pix_fmt','rgb24','pipe:1'],stdout=subprocess.PIPE)
video=subprocess.Popen(args+['-i',str(d/'dialogue_final.mp4'),'-vf',crop,'-frames:v',str(n),'-f','rawvideo','-pix_fmt','rgb24','pipe:1'],stdout=subprocess.PIPE)
sz=w*crop_h*3
errors=[];tested=0;minmatch=1.0
for i,row in enumerate(rows):
    ar=mask.stdout.read(sz);br=video.stdout.read(sz)
    if len(ar)!=sz or len(br)!=sz:
        errors.append(f'frame {i}: truncated pixels');break
    a=np.frombuffer(ar,np.uint8).reshape(-1,3).astype(np.int16)
    b=np.frombuffer(br,np.uint8).reshape(-1,3).astype(np.int16)
    idx=int(row['caption'])
    has_text=(a.max(axis=1)>90).sum()>10
    if has_text!=(idx>=0):errors.append(f'frame {i}: rendered ASS visibility mismatch')
    if idx>=0:
        actor=meta['turns'][idx]['speaker']
        color=np.array([255,215,88] if actor==0 else [164,226,243],dtype=np.int16)
        solid=(np.max(np.abs(a-color),axis=1)<25)
        if solid.sum()<30:
            errors.append(f'frame {i}: missing expected actor color');continue
        match=(np.max(np.abs(a[solid]-b[solid]),axis=1)<55).mean()
        minmatch=min(minmatch,float(match));tested+=1
        if match<.80:errors.append(f'frame {i}: incorrect burned subtitle color {match:.3f}')
r1=mask.wait();r2=video.wait()
if r1 or r2:errors.append('ffmpeg decoding error')
report={'passed':not errors,'frames_checked':len(rows),'visible_caption_frames':tested,'minimum_color_pixel_match':minmatch,'errors':errors}
(d/'overlay_qa.json').write_text(json.dumps(report,indent=2))
print(json.dumps(report,indent=2))
sys.exit(bool(errors))
