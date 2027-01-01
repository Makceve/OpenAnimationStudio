"""Generate small original named-part OBJ actors for geometry QA (not private characters)."""
from pathlib import Path
ROOT=Path(__file__).resolve().parent/'assets'
def make(name,color):
    out=ROOT/name;out.mkdir(parents=True,exist_ok=True)
    mtl=f'newmtl main\nKd {color[0]} {color[1]} {color[2]}\nnewmtl face\nKd 0.15 0.1 0.07\n'
    parts=[('body',(0,0,.70),(.32,.19,.42),'main'),('head',(0,0,1.46),(.31,.22,.30),'main'),
           ('mouth',(0,-.23,1.37),(.12,.025,.012),'face'),
           ('brow_L',(-.12,-.20,1.62),(.085,.025,.015),'face'),
           ('brow_R',(.12,-.20,1.62),(.085,.025,.015),'face'),
           ('sleeve_L',(-.41,0,.76),(.12,.12,.25),'main'),('sleeve_R',(.41,0,.76),(.12,.12,.25),'main'),
           ('leg_L',(-.15,0,.18),(.12,.13,.18),'main'),('leg_R',(.15,0,.18),(.12,.13,.18),'main')]
    obj=['mtllib character.mtl'];idx=1
    for group,c,s,mat in parts:
        obj += [f'g {group}',f'usemtl {mat}']
        for x,y,z in [(-1,-1,-1),(1,-1,-1),(1,1,-1),(-1,1,-1),(-1,-1,1),(1,-1,1),(1,1,1),(-1,1,1)]:
            obj.append(f'v {c[0]+x*s[0]:.6f} {c[1]+y*s[1]:.6f} {c[2]+z*s[2]:.6f}')
        for face in [(0,3,2,1),(4,5,6,7),(0,1,5,4),(3,7,6,2),(0,4,7,3),(1,2,6,5)]:
            obj.append('f '+' '.join(str(idx+i) for i in face))
        idx+=8
    (out/'character.obj').write_text('\n'.join(obj)+'\n',encoding='utf-8');(out/'character.mtl').write_text(mtl,encoding='utf-8')
if __name__=='__main__':
    make('DemoActorA',(.22,.52,.88));make('DemoActorB',(.85,.43,.22))
