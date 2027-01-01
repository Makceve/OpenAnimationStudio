#!/usr/bin/env python3
"""One-prompt native CPU animation: build editable scene, export rigid mesh poses, render via original SceneForge."""
import argparse, concurrent.futures, json, os, shutil, subprocess, sys, tempfile, time
from pathlib import Path
from animate import plan,run as build
ROOT=Path(__file__).resolve().parent
def render_native(p,out,renderer,blender='blender',workers=2,threads=2,spp=8,mode='turbo',audio=None):
    renderer=Path(renderer).resolve();out=Path(out).resolve()
    if not renderer.is_file():raise FileNotFoundError('Build modules/native3d first: cd modules/native3d && bash build.sh')
    if not 1<=workers<=8 or not 1<=threads<=16 or workers*threads>32:raise ValueError('Invalid native worker/thread budget')
    if not 1<=spp<=64 or mode not in ('turbo','ultra','path','temporal'):raise ValueError('Invalid render options')
    if not shutil.which('ffmpeg') or not shutil.which('ffprobe'):raise FileNotFoundError('FFmpeg and FFprobe required')
    if audio and not Path(audio).is_file():raise FileNotFoundError('Audio must be a local file you are authorized to use')
    start=time.monotonic()
    # Quality studio selects the authored lighting and scene dressing. Blender
    # generates keyframes and meshes only, never renders frames in native mode.
    p=dict(p);p['quality']='studio';qa=build(p,out,False,blender);build_s=time.monotonic()-start
    size=p['width']*p['height']*3
    with tempfile.TemporaryDirectory(prefix='native-staging-',dir=out) as td:
        wd=Path(td);t=time.monotonic()
        subprocess.run([blender,'-b',str(out/'animation.blend'),'-t','4','--python-exit-code','1',
            '--python',str(ROOT/'engine/export_native.py'),'--',str(wd)],check=True)
        manifest=json.loads((wd/'manifest.json').read_text(encoding='utf-8'));layout_s=time.monotonic()-t
        if len(manifest['frames'])!=p['frames']:raise RuntimeError('Native frame count mismatch')
        def render_one(item):
            i,f=item;frame_out=wd/f'qa_{i:05d}'
            cmd=[str(renderer),'--layout',str(wd/f),'--mode',mode,'--width',str(p['width']),
                '--height',str(p['height']),'--fps',str(p['fps']),'--frames','1','--orbit','0','--spp',str(spp),
                '--threads',str(threads),'--gi','1','--denoise','2','--aa','1','--export','0',
                '--rgb-stream','1','--out',str(frame_out)]
            result=subprocess.run(cmd,stdout=subprocess.PIPE,stderr=subprocess.PIPE,check=True)
            if len(result.stdout)!=size:raise RuntimeError(f'Frame {i} produced {len(result.stdout)} bytes, expected {size}')
            stats=json.loads((frame_out/'benchmark.json').read_text(encoding='utf-8'))
            return result.stdout,stats['total_seconds']
        t=time.monotonic();tmp=out/'native_partial.mp4'
        cmd=['ffmpeg','-v','error','-f','rawvideo','-pix_fmt','rgb24','-s',f"{p['width']}x{p['height']}",'-r',str(p['fps']),'-i','pipe:0']
        if audio:cmd+=['-i',str(Path(audio).resolve()),'-map','0:v:0','-map','1:a:0','-c:a','aac','-af','apad','-t',str(p['frames']/p['fps'])]
        else:cmd+=['-an']
        cmd+=['-c:v','libx264','-preset','fast','-crf','18','-threads','2','-pix_fmt','yuv420p','-movflags','+faststart',str(tmp)]
        proc=subprocess.Popen(cmd,stdin=subprocess.PIPE)
        secs=[]
        try:
            # Bound outstanding frames to 2*workers to avoid storing large image batches.
            with concurrent.futures.ThreadPoolExecutor(max_workers=workers) as ex:
                frames=list(enumerate(manifest['frames']))
                tasks={}
                for i in range(min(len(frames),2*workers)):tasks[i]=ex.submit(render_one,frames[i])
                for i in range(len(frames)):
                    raw,elapsed=tasks.pop(i).result()
                    proc.stdin.write(raw);secs.append(elapsed)
                    n=i+2*workers
                    if n<len(frames):tasks[n]=ex.submit(render_one,frames[n])
            proc.stdin.close()
            if proc.wait()!=0:raise RuntimeError('FFmpeg native encode failed')
        except BaseException:
            proc.kill();proc.wait();raise
        render_s=time.monotonic()-t
        subprocess.run(['ffmpeg','-v','error','-i',str(tmp),'-f','null','-'],check=True)
        v=json.loads(subprocess.check_output(['ffprobe','-v','error','-count_frames','-select_streams','v:0',
           '-show_entries','stream=nb_read_frames,width,height,r_frame_rate','-of','json',str(tmp)]))['streams'][0]
        if int(v['nb_read_frames'])!=p['frames'] or (v['width'],v['height'])!=(p['width'],p['height']):raise RuntimeError('Native video QA mismatch')
        tmp.rename(out/'animation.mp4')
    report={'passed':True,'engine':'SquareEyes SceneForge CPU V4.1 + rigid mesh bridge','mode':mode,'spp':spp,
      'workers':workers,'threads_per_worker':threads,'editable_blend':True,'blender_rendered_frames':0,'frames':p['frames'],
      'build_scene_seconds':round(build_s,3),'mesh_export_seconds':round(layout_s,3),'native_render_and_encode_seconds':round(render_s,3),
      'total_seconds':round(time.monotonic()-start,3),'native_frames_per_second':round(p['frames']/render_s,3),
      'sum_native_process_seconds':round(sum(secs),3),'native_camera':manifest,'video':v,
      'limits':['Rigid mesh objects only; not skinned mesh deformation','Native camera approximates orthographic camera with perspective','Lighting and shading differ from Cycles','Independent per-frame renderer processes; no temporal reuse across frames','No automatic speech or lip-sync inference']}
    (out/'native_report.json').write_text(json.dumps(report,indent=2),encoding='utf-8');return report
def main():
    cli=argparse.ArgumentParser(description=__doc__);cli.add_argument('prompt');cli.add_argument('--out',required=True)
    cli.add_argument('--renderer',default=str(ROOT/'modules/native3d/sceneforge'));cli.add_argument('--blender',default='blender')
    cli.add_argument('--seconds',type=int,default=2);cli.add_argument('--fps',type=int,default=12)
    cli.add_argument('--width',type=int,default=480);cli.add_argument('--height',type=int,default=270)
    cli.add_argument('--workers',type=int,default=2);cli.add_argument('--threads',type=int,default=2);cli.add_argument('--spp',type=int,default=8)
    cli.add_argument('--mode',choices=['turbo','ultra','path','temporal'],default='turbo');cli.add_argument('--audio')
    a=cli.parse_args()
    try:
        p=plan(a.prompt,a.seconds,a.fps,a.width,a.height,'studio')
        print(json.dumps(render_native(p,a.out,a.renderer,a.blender,a.workers,a.threads,a.spp,a.mode,a.audio),indent=2))
    except (OSError,ValueError,RuntimeError,subprocess.SubprocessError) as exc:cli.exit(1,f'Native render: {exc}\n')
if __name__=='__main__':main()
