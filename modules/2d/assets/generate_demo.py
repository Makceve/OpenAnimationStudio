"""Create a small entirely procedural 2D demo bundle; no private art or external files."""
import json,gzip,math
from pathlib import Path
from PIL import Image,ImageDraw
base=Path(__file__).resolve().parent
out=base/'demo_characters';out.mkdir(exist_ok=True)
models={}
# Existing renderer's palette identifiers remain backwards compatible; these artwork assets are new.
for kind,c in {'APRICOT':'#F2A34F','BLUEBERRY':'#8179C3','BANANA':'#EDB93D','PEAR':'#9DBE50','POMEGRANATE':'#D74D68'}.items():
    parts=[]
    def part(name,bone,box,pivot,color,shape):
        x0,z0,x1,z1=box;w=max(8,round((x1-x0)*150));h=max(8,round((z1-z0)*150))
        im=Image.new('RGBA',(w,h));d=ImageDraw.Draw(im)
        xy=(1,1,w-2,h-2)
        if shape=='circle':d.ellipse(xy,fill=color)
        elif shape=='rounded':d.rounded_rectangle(xy,radius=max(2,min(w,h)//4),fill=color)
        elif shape=='smile':d.arc(xy,0,180,fill=color,width=max(2,h//4))
        filename=kind.lower()+'_'+name+'.png';im.save(out/filename)
        parts.append(dict(name=kind.lower()+' | '+name,bone=bone,box=box,pivot=pivot,im=filename))
    for side,s in [('L',-1),('R',1)]:
        part('leg_'+side,'LEG_'+side,[s*.23-.07,0,s*.23+.07,.50],[s*.23,.48],c,'rounded')
    part('body','BODY',[-.53,.42,.53,1.60],[0,1.00],c,'rounded')
    for side,s in [('L',-1),('R',1)]:
        part('arm_'+side,'ARM_'+side,[s*.49-.06,.52,s*.49+.06,1.08],[s*.49,1.04],c,'rounded')
        part('eye_'+side,'EYE_'+side,[s*.19-.09,1.08,s*.19+.09,1.35],[s*.19,1.215],'#172335','rounded')
    part('mouth','MOUTH',[-.12,.79,.12,.95],[0,.87],'#172335','smile')
    part('antenna','TOP',[-.045,1.54,.045,1.78],[0,1.55],'#557E78','rounded')
    part('antenna_light','TOP',[-.10,1.73,.10,1.91],[0,1.83],'#FCF6CF','circle')
    models[kind]=parts
(out/'parts.json').write_text(json.dumps(models,indent=2))
g={'gestures':{'channels':['body','squash','eye'],'clips':{'happy_reaction':{'keys':[[0,[0,0,1]],[.3,[7,.08,1]],[.7,[-5,.02,.8]],[1.1,[0,0,1]]]}}}}
(base/'HarakatModel_2D.json.gz').write_bytes(gzip.compress(json.dumps(g).encode(),mtime=0))
print('Generated demo characters:',len(models))
