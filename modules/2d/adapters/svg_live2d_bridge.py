"""Small independent SVG Live2D v0.2.0 interchange and contact audit adapter."""
from __future__ import annotations
import hashlib, json, math, re, subprocess, xml.etree.ElementTree as ET
from pathlib import Path
from collections.abc import Callable, Mapping, Sequence

SVG = 'http://www.w3.org/2000/svg'
PIN = 'v0.2.0'
UPSTREAM = 'https://github.com/YYY-ZSJ/svg-live2d'
ALLOWED = {'svg','g','defs','path','rect','circle','ellipse','line','polyline','polygon','linearGradient','radialGradient','stop','clipPath','mask','pattern','use','symbol','title','desc'}
# Strictly static vector subset: do not silently flatten unusual or active artwork.
LOCALREF = re.compile(r'url\(\s*[\'" ]*#[\w.:-]+[\'" ]*\s*\)',re.I)
SAFE_ID = re.compile(r'^[\w.:-]+$',re.UNICODE)

def _local(tag):
    if tag.startswith('{'+SVG+'}'): return tag.split('}',1)[1]
    if '}' in tag: raise ValueError(f'unsupported SVG namespace: {tag}')
    return tag

def _attr(key, val):
    if key == '{http://www.w3.org/1999/xlink}href': key = 'href'
    if key.startswith('{http://www.w3.org/XML/1998/namespace}'): key='xml:'+key.split('}',1)[1]
    if '}' in key or key.lower().startswith('on') or key in ('xml:base',): raise ValueError(f'unsupported attribute: {key}')
    if key.lower()=='href' and not (val.startswith('#') and SAFE_ID.fullmatch(val[1:])): raise ValueError('only local SVG references allowed')
    stripped = LOCALREF.sub('',val)
    if re.search(r'url\s*\(|@import|javascript:|https?://|data:|\\', stripped, re.I): raise ValueError('external or executable SVG reference')
    return key,val

def read_svg(path: str|Path):
    data=Path(path).read_bytes()
    if len(data)>25_000_000: raise ValueError('SVG size limit')
    if re.search(rb'<!DOCTYPE|<!ENTITY|<\?xml-stylesheet',data,re.I): raise ValueError('unsafe SVG declaration')
    root=ET.fromstring(data)
    if _local(root.tag)!='svg': raise ValueError('SVG root required')
    ids=set()
    def visit(e):
        tag=_local(e.tag)
        if tag not in ALLOWED: raise ValueError(f'unsupported tag: {tag}')
        if e.text and e.text.strip() or e.tail and e.tail.strip(): raise ValueError('text requires paths before import')
        attrs=dict(_attr(k,v) for k,v in e.attrib.items())
        if 'id' in attrs:
            if not SAFE_ID.fullmatch(attrs['id']) or attrs['id'] in ids: raise ValueError('invalid/duplicate SVG id')
            ids.add(attrs['id'])
        return [tag,attrs,*[visit(x) for x in e]]
    ast=visit(root)
    # XML namespace only on outer root. Upstream represents names in a JSON AST.
    ast[1]['xmlns']=SVG
    if 'viewBox' not in ast[1]: raise ValueError('explicit viewBox required')
    view=[float(x) for x in re.split(r'[\s,]+',ast[1]['viewBox'].strip())]
    if len(view)!=4 or not all(math.isfinite(x) for x in view) or min(view[2:])<=0: raise ValueError('invalid viewBox')
    return ast,view,hashlib.sha256(data).hexdigest()

def _index(ast):
    nodes={}
    def visit(n,parents=()):
        tag,attrs,*children=n
        if 'id' in attrs:
            nodes[attrs['id']]={'tag':tag,'ancestors':parents,'transform':attrs.get('transform',''),'node':n}
        for child in children: visit(child,parents+((attrs.get('id') or tag),))
    visit(ast);return nodes

def prepare_svg(svg, mapping:Mapping[str,str], *, duration=1):
    """Return native-format blank art project and separate explicit SquareEyes map.
    Bone rig must be authored later; no automatic arbitrary mesh rig claimed.
    """
    ast,view,digest=read_svg(svg);nodes=_index(ast)
    if not mapping or not all(isinstance(k,str) and k and isinstance(v,str) for k,v in mapping.items()): raise ValueError('nonempty explicit map required')
    if len(set(mapping.values()))!=len(mapping): raise ValueError('distinct target IDs required')
    for k,v in mapping.items():
        if v not in nodes or nodes[v]['tag'] not in {'g','path','rect','circle','ellipse','polygon','polyline','line','use'}: raise ValueError(f'missing/unrenderable map: {k} -> {v}')
    if not math.isfinite(duration) or duration<=0: raise ValueError('duration must be positive')
    project={'format':'svg-live2d.studio','version':2,'title':Path(svg).stem,'view':view,
      'source':{'name':Path(svg).name,'sha256':None,'svg':ast},
      'rig':{'parameters':{},'bone':None,'surfaces':[],'eyes':[],'strands':[],'occlusion':[],'physics':[]},
      'pose':{},'animation':{'duration':duration,'tracks':{}},
      'history':{'cursor':0,'entries':[]},'revision':0,'provenance':{'source':'created-in-studio'}}
    manifest={'format':'squareeyes-svg-layer-map.v1','source_sha256':digest,'source_name':Path(svg).name,
      'view':view,'mapping':{k:{'id':v,**{a:b for a,b in nodes[v].items() if a!='node'}} for k,v in mapping.items()},'native_rig_authored':False}
    return project,manifest

def write_project(svg, mapping, output, manifest, duration=1):
    project, mapped=prepare_svg(svg,mapping,duration=duration)
    # Exclusive files avoid destructive overwrite; check both before writing.
    paths=[Path(output),Path(manifest)]
    if len({p.resolve() for p in [Path(svg),*paths]})!=3 or any(p.exists() for p in paths):
        raise FileExistsError('use new distinct paths; originals retained')
    for path,obj in zip(paths,[project,mapped]):
        with path.open('x',encoding='utf-8') as f: json.dump(obj,f,ensure_ascii=False,indent=2)
    return mapped

def export_source(project, output):
    """Serialize static AST (not posed/deformed output); independently validate."""
    data=json.loads(Path(project).read_text(encoding='utf-8'))
    if data.get('format')!='svg-live2d.studio' or data.get('version')!=2: raise ValueError('native v2 project required')
    def element(n,root=False):
        if not isinstance(n,list) or len(n)<2 or n[0] not in ALLOWED or not isinstance(n[1],dict): raise ValueError('unsupported SVG AST')
        attrs={k:v for k,v in n[1].items() if k!='xmlns'}
        attrs=dict(_attr(k,v) for k,v in attrs.items())
        if root: attrs['xmlns']=SVG
        e=ET.Element(n[0],attrs)
        for c in n[2:]:e.append(element(c))
        return e
    if Path(output).exists() or Path(output).resolve()==Path(project).resolve(): raise FileExistsError('output must be new')
    content=ET.tostring(element(data['source']['svg'],True),encoding='utf-8',xml_declaration=True)
    with Path(output).open('xb') as f:f.write(content)

def audit_feet(evaluate:Callable[[str,float],Mapping[str,Sequence[float]]],
               feet:Mapping[str,Sequence[tuple[float,float]]], duration:float, floor_y:float,
               fps=24, oversample=4, tolerance=.1, anchors=('heel','ball'), sole=('heel','ball','toe')):
    """Evaluate transformed world points. Positive Y down. Units match source.
    Each support interval independently resets anchor. Both endpoints and 4x frame samples tested.
    Offscreen samples are required; missing/invalid samples fail closed.
    """
    if duration<=0 or fps<=0 or oversample<1 or tolerance<0 or not all(math.isfinite(x) for x in [duration,floor_y,tolerance]):raise ValueError('bad audit settings')
    step=1/(fps*oversample)
    times={0.,duration,*[i*step for i in range(math.floor(duration/step)+1)]}
    for holds in feet.values():
        for a,b in holds:
            if not 0<=a<=b<=duration: raise ValueError('bad support interval')
            times.update([a,b])
    times=sorted(times); errors=[]
    peak={'drift':{'error':0},'penetration':{'error':0}}
    def record(kind,foot,label,t,value):
        entry={'kind':kind,'foot':foot,'point':label,'time':t,'error':value}
        if value>peak[kind]['error']:peak[kind]=entry
        if value>tolerance:errors.append(entry)
    for name,holds in feet.items():
        cache={}
        for t in times:
            try:
                p=evaluate(name,t); pts={}
                for label in set(anchors)|set(sole):
                    x,y=p[label]
                    if not all(math.isfinite(v) for v in (x,y)): raise ValueError()
                    pts[label]=(x,y)
                cache[t]=pts
            except (KeyError,TypeError,ValueError,OverflowError):
                errors.append({'kind':'unresolved','foot':name,'time':t})
                continue
            for label in sole:record('penetration',name,label,t,max(0.,pts[label][1]-floor_y))
        for a,b in holds:
            if a not in cache:continue
            for t in times:
                if a<=t<=b and t in cache:
                    for label in anchors:record('drift',name,label,t,math.dist(cache[a][label],cache[t][label]))
    return {'passed':not errors,'samples':len(times)*len(feet),'peak':peak,'errors':errors,'fps':fps*oversample,
            'scope':'sampled selected contour points, not continuous collision certification'}

def upstream_cli(checkout, op, input_file, *, output=None, node='node', trusted=False):
    """Opt-in verified checkout. Only read operations and new-file export permitted.
    Do not download/install/execute anything automatically.
    """
    root=Path(checkout).resolve()
    if not trusted: raise PermissionError('explicit reviewed checkout required')
    def git(*args):
        return subprocess.run(['git','-C',str(root),*args],check=True,capture_output=True,text=True,timeout=20).stdout.strip()
    if git('rev-parse','HEAD')!=git('rev-parse',PIN+'^{commit}') or git('status','--porcelain'):raise ValueError('checkout must be clean at pinned tag')
    if git('remote','get-url','origin').removesuffix('.git')!=UPSTREAM:raise ValueError('unexpected upstream origin')
    allowed={'info','layers','svg'}
    if op not in allowed:raise ValueError('operation not allowed')
    args=[node,str(root/'studio'/'cli.mjs'),op,str(Path(input_file).resolve())]
    if op=='svg':
        if output is None or Path(output).exists():raise ValueError('new output required')
        args.append(str(Path(output).resolve()))
    return subprocess.run(args,cwd=root,check=True,capture_output=True,text=True,timeout=60).stdout

def authored_rig(source_project, spec, output):
    """Attach explicit authored bone/mesh/parameter specification to a new project.
    Not auto rigging: caller provides pivots, mesh and weights in source coordinates.
    """
    import copy
    source_project=Path(source_project);output=Path(output)
    if output.exists() or output.resolve()==source_project.resolve():raise FileExistsError('new project required')
    p=json.loads(source_project.read_text()); spec=copy.deepcopy(spec)
    if p.get('format')!='svg-live2d.studio' or p.get('version')!=2:raise ValueError('native v2 project required')
    nodes=_index(p['source']['svg']);bones=spec['bones'];skins=spec['skins'];params=spec['parameters'];anim=spec['animation']
    ids={b['id'] for b in bones}
    if not ids or len(ids)!=len(bones):raise ValueError('duplicate/empty bones')
    seen=set()
    for b in bones:
        if b.get('parent') is not None and b['parent'] not in seen:raise ValueError('parent must precede child')
        if not all(math.isfinite(b[k]) for k in ('x','y','angle','length')) or b['length']<=0:raise ValueError('invalid bone geometry')
        for drivers in b.get('drivers',{}).values():
            if not all(d['parameter'] in params and math.isfinite(d['gain']) for d in drivers):raise ValueError('invalid parameter driver')
        seen.add(b['id'])
    for skin in skins:
        if skin['target'] not in nodes:raise ValueError('unknown skin target')
        vertices=skin['mesh']['vertices'];tris=skin['mesh']['triangles'];weights=skin['vertexWeights']
        if not vertices or len(vertices)!=len(weights) or any(len(v)!=2 or not all(math.isfinite(x) for x in v) for v in vertices):raise ValueError('invalid vertices')
        if any(len(t)!=3 or len(set(t))!=3 or not all(isinstance(i,int) and 0<=i<len(vertices) for i in t) for t in tris):raise ValueError('bad triangles')
        if any(not w or set(w)-ids or any(not math.isfinite(x) or x<0 for x in w.values()) or sum(w.values())<=0 for w in weights):raise ValueError('invalid weights')
    duration=float(anim['duration'])
    if not math.isfinite(duration) or duration<=0:raise ValueError('invalid animation duration')
    for name,v in params.items():
        if not all(math.isfinite(v[k]) for k in ('min','max','default')) or not v['min']<=v['default']<=v['max']:raise ValueError('invalid parameter range')
    for name,keys in anim['tracks'].items():
        if name not in params:raise ValueError('unknown animated parameter')
        if any(len(k)!=2 or not all(math.isfinite(x) for x in k) or not 0<=k[0]<=duration or not params[name]['min']<=k[1]<=params[name]['max'] for k in keys) or any(a[0]>=b[0] for a,b in zip(keys,keys[1:])):raise ValueError('invalid keys')
    p['rig'].update(parameters=params,bones=bones,skins=skins)
    p['pose']={k:v['default'] for k,v in params.items()};p['animation']=anim
    p['history']={'cursor':0,'entries':[]};p['revision']=int(p.get('revision',0))+1
    with output.open('x',encoding='utf-8') as f:json.dump(p,f,ensure_ascii=False,indent=2)
    return {'bone_count':len(bones),'skin_count':len(skins),'parameter_count':len(params),'duration':duration}
