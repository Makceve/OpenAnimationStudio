"""Blender to original SceneForge rigid mesh snapshots. Only original robot rig supported."""
import bpy,sys,json,math,struct
from mathutils import Vector
from pathlib import Path
out=Path(sys.argv[-1]);out.mkdir(exist_ok=True,parents=True)
s=bpy.context.scene;rig=next(o for o in s.objects if o.type=='ARMATURE')
s.frame_set(s.frame_start);dg=bpy.context.evaluated_depsgraph_get()
def arr(v):return [float(x) for x in v]
def srgb(v):
    v=max(0,min(1,float(v)))
    return round(255*(12.92*v if v<=.0031308 else 1.055*v**(1/2.4)-.055))
materials={}; fixtures=[]
for index, ob in enumerate(o for o in s.objects if o.type=='MESH' and not o.hide_render):
    if ob.data.shape_keys is not None or any(m.type=='ARMATURE' for m in ob.modifiers):
        raise ValueError('Native bridge supports rigid generated objects, not deforming skinned meshes')
    e=ob.evaluated_get(dg);me=e.to_mesh()
    try:
        me.calc_loop_triangles()
        if len(me.materials)!=1 or not me.materials[0]:raise ValueError('One material per rigid object is required')
        mat=me.materials[0]
        if mat.name not in materials:
            col=mat.diffuse_color;rough=.58;metal=0
            if mat.use_nodes:
                bs=next((n for n in mat.node_tree.nodes if n.type=='BSDF_PRINCIPLED'),None)
                if bs:col=bs.inputs['Base Color'].default_value;rough=bs.inputs['Roughness'].default_value;metal=bs.inputs['Metallic'].default_value
            materials[mat.name]={'name':mat.name,'rgb':[srgb(c) for c in col[:3]],'roughness':float(rough),'metallic':float(metal)}
        # Per-corner normals preserve flats and rounded edges; local geometry is stored once.
        normals=me.corner_normals;verts=bytearray();triangles=bytearray();i=0
        for tri in me.loop_triangles:
            a,b,c=[me.vertices[v].co for v in tri.vertices]
            if (b-a).cross(c-a).length<1e-10:continue
            for vid,lid in zip(tri.vertices,tri.loops):
                p=me.vertices[vid].co;n=normals[lid].vector
                verts.extend(struct.pack('<6f',*p,*n))
            triangles.extend(struct.pack('<3I',i,i+1,i+2));i+=3
        if not i:raise ValueError('Empty mesh')
        name=f'mesh_{index:03d}.oasmesh'
        (out/name).write_bytes(b'OASMESH1'+struct.pack('<2I',i,i//3)+verts+triangles)
        fixtures.append((ob,name,mat.name))
    finally:e.to_mesh_clear()

def layout(f):
    s.frame_set(f);bpy.context.view_layer.update()
    objs=[]
    for ob,name,material in fixtures:
        m=ob.matrix_world;nm=m.to_3x3().inverted().transposed()
        objs.append({'type':'mesh','name':ob.name,'material':material,'mesh_file':name,
            'matrix':[float(m[i][j]) for i in range(3) for j in range(4)],
            'normal_matrix':[float(nm[i][j]) for i in range(3) for j in range(3)]})
    # Original Blender camera is orthographic. SceneForge camera uses a narrow
    # perspective lens aimed at the same framing plane; not a pixel-exact camera.
    cam=s.camera; fw=cam.matrix_world.to_quaternion() @ Vector((0,0,-1))
    target=cam.location + fw*((rig.location+Vector((0,0,1.25))-cam.location).dot(fw))
    fr=cam.data.view_frame(scene=s);vertical=max(p.y for p in fr)-min(p.y for p in fr)
    distance=min(25.,vertical/(2*math.tan(math.radians(5.2)/2)))
    eye=target-fw*distance;fov=math.degrees(2*math.atan(vertical/(2*distance)))
    right=fw.cross(Vector((0,0,1))).normalized();up=right.cross(fw)
    sy=math.tan(math.radians(fov)/2);sx=sy*s.render.resolution_x/s.render.resolution_y
    bounds=[1.,1.,0.,0.]
    for ob,_,_ in fixtures:
        if ob.parent!=rig:continue
        for corner in ob.bound_box:
            rel=ob.matrix_world@Vector(corner)-eye;z=rel.dot(fw)
            if z<=0:raise ValueError('Native camera behind character')
            x=.5+.5*rel.dot(right)/(z*sx);y=.5+.5*rel.dot(up)/(z*sy)
            bounds=[min(bounds[0],x),min(bounds[1],y),max(bounds[2],x),max(bounds[3],y)]
    if min(bounds[:2])<0 or max(bounds[2:])>1:raise ValueError(f'Native camera clips character at frame {f}')
    lights=[]
    for ob in s.objects:
        if ob.type!='LIGHT' or ob.data.type!='AREA':continue
        q=ob.matrix_world.to_quaternion();size=ob.data.size*.5
        lights.append({'position':arr(ob.location),'u':arr(q@Vector((size,0,0))),'v':arr(q@Vector((0,size,0))),
                'color':arr(ob.data.color),'power':float(ob.data.energy*.20)})
    if not lights:lights=[{'position':[-3,-4,5],'u':[1,0,0],'v':[0,1,0],'color':[1,.8,.7],'power':100}]
    return {'schema':'sceneforge-1','camera':{'eye':arr(eye),'target':arr(target),'fov':fov},
            'sky':[.38,.50,.69],'materials':list(materials.values()),'lights':lights,'objects':objs},bounds

bounds=[1,1,0,0];frames=[]
for f in range(s.frame_start,s.frame_end+1):
    l,b=layout(f)
    path=out/f'frame_{f-s.frame_start:05d}.json'
    path.write_text(json.dumps(l,separators=(',',':')),encoding='utf-8')
    frames.append(path.name);bounds=[min(bounds[0],b[0]),min(bounds[1],b[1]),max(bounds[2],b[2]),max(bounds[3],b[3])]
(out/'manifest.json').write_text(json.dumps({'schema':1,'frames':frames,'mesh_count':len(fixtures),
   'camera_bounds':[round(v,5) for v in bounds],'camera':'narrow perspective approximation of original orthographic framing','checked_integer_frames':len(frames)},indent=2),encoding='utf-8')
