import json,base64,io
from pathlib import Path
from rig2d import RigLibrary
from render2d import background
BASE=Path(__file__).parent
def export(scene,path):
 lib=RigLibrary()
 def uri(p):return 'data:image/png;base64,'+base64.b64encode(p.read_bytes()).decode()
 assets={p.name:uri(p) for p in lib.root.glob('*.png')}
 buf=io.BytesIO();background(scene['width'],scene['height']).save(buf,format='PNG')
 data={'__SCENE__':scene,'__MODELS__':lib.models,'__IMAGES__':assets,'__MOTION__':lib.motion_lib['gestures'],'__BACKGROUND__':'data:image/png;base64,'+base64.b64encode(buf.getvalue()).decode()}
 s=(BASE/'editor_template.html').read_text()
 for k,v in data.items():s=s.replace(k,json.dumps(v,ensure_ascii=False,separators=(',',':')).replace('</','<\\/'))
 Path(path).write_text(s)
if __name__=='__main__':
 import sys
 export(json.loads(Path(sys.argv[1]).read_text()),sys.argv[2])
