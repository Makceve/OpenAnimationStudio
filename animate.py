#!/usr/bin/env python3
"""One-prompt procedural animation: validate -> keyframe -> render -> verify."""
import argparse,json,subprocess,shutil,re,sys,os,time
from pathlib import Path
ROOT=Path(__file__).resolve().parent
ACTIONS={
 'walk':('walk','stroll','yur','юриш','юради','идёт','идет','ходит','шага'),
 'jump':('jump','hop','sakra','сакра','прыга','прыж'),
 'wave':('wave','greet','salom','салом','қўл силк','кол силк','машет','привет','волн'),
 'dance':('dance','raqs','рақс','ракс','танцу','танец'),
}
ENVIRONMENTS={'garden':('garden','park','bog','боғ','бог','парк','сад'),
 'winter':('snow','winter','qor','қор','кор','снег','зим'),
 'studio':('studio','room','xona','хона','студ','комнат'),
 'beach':('beach','sea','dengiz','денгиз','пляж','мор')}
def plan(prompt,seconds=6,fps=24,width=1280,height=720,quality='preview'):
    if not isinstance(prompt,str) or not prompt.strip() or len(prompt)>2000: raise ValueError('Enter 1–2000 characters')
    if not 2<=seconds<=60 or fps not in (12,24,30,60) or (width,height) not in [(480,270),(640,360),(1280,720),(1920,1080),(720,1280),(1080,1920)]: raise ValueError('Unsupported render settings')
    if quality not in ('preview','studio'): raise ValueError('Unknown render quality')
    p=prompt.lower()
    actions=sorted([(p.find(k),act) for act,words in ACTIONS.items() for k in words if k in p])
    order=list(dict.fromkeys(a for _,a in actions))
    if not order: raise ValueError('Offline planner supports walk, jump, wave or dance. Use one or more of these actions.')
    env=next((e for e in ('winter','beach','studio','garden') if any(k in p for k in ENVIRONMENTS[e])),'garden')
    color=next((v for k,v in [('blue','blue'),('синий','blue'),('кўк','blue'),('kok','blue'),('red','red'),('красн','red'),('қизил','red'),('qizil','red'),('green','green'),('зелён','green'),('яшил','green'),('yashil','green')] if k in p),'amber')
    n=round(seconds*fps)
    shots=[{'action':a,'start':i*n//len(order)+1,'end':(i+1)*n//len(order),'camera':'wide' if i%2==0 else 'medium'} for i,a in enumerate(order)]
    return dict(schema=1,prompt=prompt,planner='offline-keywords-v1',environment=env,character=color,frames=n,fps=fps,width=width,height=height,quality=quality,shots=shots)
def validate(p):
    assert p['schema']==1 and p['environment'] in ENVIRONMENTS and p['character'] in ('blue','red','green','amber')
    assert p['fps'] in (12,24,30,60) and 2*p['fps']<=p['frames']<=60*p['fps']
    assert (p['width'],p['height']) in [(480,270),(640,360),(1280,720),(1920,1080),(720,1280),(1080,1920)]
    assert p.get('quality','preview') in ('preview','studio')
    expected=1
    for s in p['shots']:
        assert s['action'] in ACTIONS and s['camera'] in ('wide','medium') and s['start']==expected and s['end']>=s['start']
        expected=s['end']+1
    assert expected==p['frames']+1
    return p
def run(p,out,render=True,blender='blender',audio=None):
    validate(p)
    out=Path(out).resolve()
    if out.exists(): raise FileExistsError('Choose a new output directory')
    if audio and not Path(audio).is_file(): raise ValueError('Audio must be an existing local file you may use.')
    if not shutil.which(blender): raise FileNotFoundError('Blender not found; use --blender PATH or add it to PATH.')
    if render and (not shutil.which('ffmpeg') or not shutil.which('ffprobe')): raise FileNotFoundError('Rendering requires ffmpeg and ffprobe on PATH.')
    out.mkdir(parents=True)
    (out/'storyboard.json').write_text(json.dumps(p,indent=2,ensure_ascii=False),encoding='utf-8')
    start=time.monotonic()
    cmd=[blender,'-b','-t','4','--factory-startup','--python-exit-code','1','--python',str(ROOT/'engine/build_scene.py'),'--',str(out),'render' if render else 'project']
    subprocess.run(cmd,check=True)
    if not (out/'animation.blend').is_file(): raise RuntimeError('Project missing')
    subprocess.run([blender,'-b',str(out/'animation.blend'),'-t','2','--python-exit-code','1','--python',str(ROOT/'engine/verify_scene.py'),'--',str(out/'reopen.json')],check=True)
    qa=json.loads((out/'scene_qa.json').read_text(encoding='utf-8'))
    qa['reopen']=json.loads((out/'reopen.json').read_text(encoding='utf-8'))
    if not qa['passed']: raise RuntimeError('Scene QA failed')
    if render:
        if audio:
            subprocess.run(['ffmpeg','-v','error','-i',str(out/'silent.mp4'),'-i',str(Path(audio).resolve()),'-map','0:v:0','-map','1:a:0','-c:v','copy','-c:a','aac','-af','apad','-t',str(p['frames']/p['fps']),'-movflags','+faststart',str(out/'animation.mp4')],check=True)
            (out/'silent.mp4').unlink()
        else: (out/'silent.mp4').rename(out/'animation.mp4')
        f=out/'animation.mp4'
        subprocess.run(['ffmpeg','-v','error','-i',str(f),'-f','null','-'],check=True)
        stream=json.loads(subprocess.check_output(['ffprobe','-v','error','-count_frames','-select_streams','v:0','-show_entries','stream=nb_read_frames,width,height,r_frame_rate','-of','json',str(f)]))['streams'][0]
        assert int(stream['nb_read_frames'])==p['frames'] and (stream['width'],stream['height'])==(p['width'],p['height'])
        qa['video']=stream
    qa['elapsed_seconds']=round(time.monotonic()-start,2)
    (out/'report.json').write_text(json.dumps(qa,indent=2),encoding='utf-8')
    return qa
def doctor(blender='blender'):
    """Read-only dependency and version check; no install or network access."""
    report={'python':{'version':sys.version.split()[0],'ok':sys.version_info >= (3,11)}}
    for name,cmd in [('blender',blender),('ffmpeg','ffmpeg'),('ffprobe','ffprobe')]:
        path=shutil.which(cmd)
        item={'found':bool(path),'ok':False}
        if path:
            try:
                flag='--version' if name=='blender' else '-version'
                version=subprocess.check_output([path,flag],stderr=subprocess.STDOUT,timeout=12,text=True,errors='replace').splitlines()[0]
                item['version']=version
                item['ok']=True
                if name=='blender':
                    m=re.search(r'Blender (\d+)\.(\d+)',version)
                    item['ok']=bool(m and tuple(map(int,m.groups()))>=(4,3))
            except (subprocess.SubprocessError,OSError,IndexError): item['error']='Version check failed'
        report[name]=item
    report['project_ready']=report['python']['ok'] and report['blender']['ok']
    report['render_ready']=report['project_ready'] and report['ffmpeg']['ok'] and report['ffprobe']['ok']
    return report

def main():
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('prompt',nargs='?');cli.add_argument('--out');cli.add_argument('--seconds',type=int,default=6);cli.add_argument('--fps',type=int,default=24);cli.add_argument('--width',type=int,default=1280);cli.add_argument('--height',type=int,default=720)
    mode=cli.add_mutually_exclusive_group();mode.add_argument('--project-only',action='store_true');mode.add_argument('--plan-only',action='store_true');mode.add_argument('--doctor',action='store_true')
    cli.add_argument('--blender',default='blender');cli.add_argument('--audio');cli.add_argument('--quality',choices=['preview','studio'],default='preview')
    a=cli.parse_args()
    if a.doctor:
        r=doctor(a.blender);print(json.dumps(r,indent=2));return 0 if r['render_ready'] else 1
    if not a.prompt: cli.error('provide a prompt, or use --doctor')
    try:
        p=plan(a.prompt,a.seconds,a.fps,a.width,a.height,a.quality)
        if a.plan_only:
            print(json.dumps(p,indent=2,ensure_ascii=False));return 0
        if not a.out: cli.error('--out is required unless using --doctor or --plan-only')
        print(json.dumps(run(p,a.out,not a.project_only,a.blender,a.audio),indent=2));return 0
    except (ValueError,OSError,RuntimeError,subprocess.SubprocessError) as exc:
        cli.exit(1,f'OpenAnimationStudio: {exc}\n')
if __name__=='__main__':sys.exit(main())
