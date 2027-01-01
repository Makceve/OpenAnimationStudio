"""Blender backend. Rigid-joint 3D demo robot, editable armature and actual camera."""
import bpy, math, sys, json
from pathlib import Path
from mathutils import Vector
root=Path(sys.argv[sys.argv.index('--')+1]); render=sys.argv[-1]=='render'
p=json.loads((root/'storyboard.json').read_text(encoding='utf-8'))
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
sc=bpy.context.scene
quality=p.get('quality','preview')
sc.render.engine='CYCLES' if quality=='studio' else 'BLENDER_WORKBENCH'
if quality=='studio':
    sc.cycles.device='CPU';sc.cycles.samples=40;sc.cycles.use_denoising=False
    sc.cycles.max_bounces=4;sc.cycles.diffuse_bounces=2;sc.cycles.glossy_bounces=2
    sc.view_settings.view_transform='AgX'
    sc.world.use_nodes=True;bg=sc.world.node_tree.nodes.get('Background');bg.inputs['Color'].default_value=(.38,.52,.72,1);bg.inputs['Strength'].default_value=.22
sc.render.resolution_x=p['width'];sc.render.resolution_y=p['height'];sc.render.resolution_percentage=100
sc.render.fps=p['fps'];sc.frame_start=1;sc.frame_end=p['frames']
sh=sc.display.shading
sh.light='STUDIO';sh.studiolight_rotate_z=0.25;sh.color_type='MATERIAL';sh.show_shadows=True;sh.show_cavity=True;sh.cavity_type='BOTH';sh.curvature_ridge_factor=1.1;sh.curvature_valley_factor=.85;sh.show_specular_highlight=True;sh.background_type='WORLD';sh.show_object_outline=False
sc.world.color=(.09,.13,.17)
def mat(name,c):
    m=bpy.data.materials.new(name);m.diffuse_color=(*c,1)
    if quality=='studio':
        m.use_nodes=True;bs=m.node_tree.nodes.get('Principled BSDF');bs.inputs['Base Color'].default_value=(*(v*.56 for v in c),1) if name=='Coat' else (*c,1);bs.inputs['Roughness'].default_value=.42 if name in ('Coat','Steel') else .58;bs.inputs['Metallic'].default_value=.32 if name=='Steel' else 0
    return m
palette={'blue':(.16,.47,.86),'red':(.84,.32,.29),'green':(.27,.68,.42),'amber':(.94,.55,.18)}
coat=mat('Coat',palette[p['character']]);warm=mat('Cream',(.98,.91,.72));dark=mat('Ink',(.045,.07,.12));metal=mat('Steel',(.32,.42,.54));mint=mat('Mint',(.23,.65,.56));rose=mat('Coral',(.96,.42,.38))
floor=mat('Ground',{'garden':(.29,.56,.42),'winter':(.75,.87,.93),'studio':(.30,.38,.47),'beach':(.83,.68,.42)}[p['environment']])
def mesh(name,loc,scale,m,shape='cube',bevel=.1):
    if shape=='sphere': bpy.ops.mesh.primitive_uv_sphere_add(segments=24,ring_count=12,location=loc)
    else: bpy.ops.mesh.primitive_cube_add(size=2,location=loc)
    o=bpy.context.object;o.name=name;o.scale=scale
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    o.data.materials.append(m)
    if shape=='cube' and bevel:
        mod=o.modifiers.new('Rounded corners','BEVEL');mod.width=bevel;mod.segments=4
        o.modifiers.new('Weighted normals','WEIGHTED_NORMAL')
    if shape=='sphere':
        for poly in o.data.polygons:poly.use_smooth=True
    return o
def attach(o,bone):
    w=o.matrix_world.copy();o.parent=rig;o.parent_type='BONE';o.parent_bone=bone;o.matrix_world=w;return o
bpy.ops.object.armature_add();rig=bpy.context.object;rig.name='Robot — editable rig'
bpy.ops.object.mode_set(mode='EDIT');eb=rig.data.edit_bones;eb.remove(eb[0])
def bone(n,h,t,parent=None):
    b=eb.new(n);b.head=h;b.tail=t
    if parent:b.parent=eb[parent]
    return b
bone('root',(0,0,0),(0,0,.42));bone('body',(0,0,.82),(0,0,1.46),'root')
bone('head',(0,0,1.48),(0,0,2.02),'body')
for side,sign in [('L',-1),('R',1)]:
    x=.25*sign
    bone('hip.'+side,(x,0,.89),(x,0,.55),'root')
    bone('knee.'+side,(x,0,.55),(x,0,.19),'hip.'+side)
    bone('foot.'+side,(x,0,.19),(x,-.24,.19),'knee.'+side)
    x=.47*sign
    bone('arm.'+side,(x,0,1.37),(x+.23*sign,0,1.07),'body')
    bone('elbow.'+side,(x+.23*sign,0,1.07),(x+.37*sign,-.04,.90),'arm.'+side)
bpy.ops.object.mode_set(mode='OBJECT')
attach(mesh('Rounded coat',(0,0,1.17),(.42,.29,.37),coat),'body')
attach(mesh('Belly',(0,-.294,1.17),(.19,.04,.19),warm,'sphere'),'body')
attach(mesh('Head',(0,0,1.87),(.43,.32,.36),coat),'head')
attach(mesh('Face panel',(0,-.28,1.88),(.34,.095,.25),warm),'head')
eyes=[]
for s in (-1,1):
    eyes.append(attach(mesh('Square eye '+str(s),(.15*s,-.385,1.94),(.092,.024,.105),dark,bevel=.023),'head'))
    eyes.append(attach(mesh('Eye sparkle '+str(s),(.15*s-.026,-.413,1.974),(.021,.009,.024),warm,bevel=.007),'head'))
    attach(mesh('Cheek '+str(s),(.225*s,-.377,1.79),(.06,.018,.034),rose,'sphere'),'head')
attach(mesh('Smile',(0,-.39,1.76),(.095,.024,.024),dark,bevel=.022),'head')
attach(mesh('Antenna',(0,0,2.30),(.035,.035,.10),metal,bevel=.02),'head')
attach(mesh('Antenna light',(0,0,2.42),(.075,.075,.075),mint,'sphere'),'head')
def segment(n,a,b,r,m,parent):
    a=Vector(a);b=Vector(b)
    o=mesh(n,(a+b)/2,(r,r,(b-a).length/2),m,'sphere')
    o.rotation_euler=(b-a).to_track_quat('Z','Y').to_euler()
    bpy.context.view_layer.update()
    return attach(o,parent)
for side,s in [('L',-1),('R',1)]:
    x=.25*s
    segment('Thigh '+side,(x,0,.86),(x,0,.55),.11,metal,'hip.'+side)
    segment('Shin '+side,(x,0,.55),(x,0,.19),.095,coat,'knee.'+side)
    attach(mesh('Shoe '+side,(x,-.10,.12),(.17,.25,.12),dark,bevel=.07),'foot.'+side)
    x=.47*s
    a=(x,0,1.37);b=(x+.23*s,0,1.07);c=(x+.37*s,-.04,.90)
    segment('Upper arm '+side,a,b,.095,metal,'arm.'+side)
    segment('Forearm '+side,b,c,.105,coat,'elbow.'+side)
    attach(mesh('Glove '+side,c,(.125,.115,.14),warm,'sphere'),'elbow.'+side)
mesh('Ground',(0,0,-.14),(15,15,.14),floor,bevel=0)
if p['environment']!='studio':
    for i,(x,y) in enumerate([(-3,2),(3,3),(-5,4),(5,5),(-2.5,5)]):
        if p['environment']=='beach':
            mesh('Shell '+str(i),(x,y,.2),(.28,.24,.16),rose,'sphere');continue
        mesh('Trunk '+str(i),(x,y,.62),(.14,.14,.65),metal,bevel=.07)
        for dx,dz,r in [(0,1.75,.63),(-.39,1.45,.42),(.37,1.43,.43)]:
            mesh('Rounded foliage',(x+dx,y,dz),(r,r,r),warm if p['environment']=='winter' else mint,'sphere')
else:
    for x,c in [(-3,mint),(3,rose)]:
        mesh('Stage block',(x,2,.6),(.6,.6,.6),c)
if quality=='studio':
    def area(name,loc,target,power,size,color):
        d=bpy.data.lights.new(name,'AREA'); d.energy=power; d.shape='DISK'; d.size=size; d.color=color
        ob=bpy.data.objects.new(name,d); sc.collection.objects.link(ob);ob.location=loc
        ob.rotation_euler=(Vector(target)-ob.location).to_track_quat('-Z','Y').to_euler()
    area('Soft warm key',(-3,-4,6),(0,0,1),650,4,(1,.83,.68))
    area('Cool fill',(5,-2,4),(0,0,1),350,5,(.66,.83,1))
    area('Rim glow',(1,5,5),(0,0,1),900,3,(1,.91,.72))
    if p['environment'] in ('garden','winter'):
        snow=mat('Snow highlights',(.94,.98,1))
        gravel=mat('Soft path',(.50,.63,.59) if p['environment']=='garden' else (.83,.91,.96))
        mesh('Curved stage path',(0,0,-.035),(2.7,1.3,.035),gravel,'sphere')
        for j,(x,y,r) in enumerate([(-2.7,.8,.28),(2.6,1.25,.40),(-1.8,2.8,.22),(2,3.1,.34),(-4.5,1.4,.33)]):
            mesh('Ground accent '+str(j),(x,y,.07),(r,r*.85,r*.45),snow if p['environment']=='winter' else mint,'sphere')
        for j,(x,y,siz) in enumerate([(-4,7,1.4),(0,8,1.3),(4,7,1.6)]):
            mesh('Distant rounded hill '+str(j),(x,y,.24),(siz*1.5,siz,.92),snow if p['environment']=='winter' else floor,'sphere')
# Invisible skeleton remains accessible for editing.
rig.show_in_front=True
PB=rig.pose.bones
for b in PB:b.rotation_mode='XYZ'
def smooth(u):return u*u*(3-2*u)
def set_pose(frame,shot,prior_x):
    u=(frame-shot['start'])/max(1,shot['end']-shot['start']);u=max(0,min(1,u))
    wave=math.sin(2*math.pi*2*u); envelope=math.sin(math.pi*u)**2
    action=shot['action'];x=prior_x
    root_offset=0
    pose={b.name:[0.,0.,0.] for b in PB}
    if action=='walk':
        x+=1.4*smooth(u)
        # opposing stride & arm swing; root elevation adjusted using sole locations below.
        for side,sign in [('L',-1),('R',1)]:
            pose['hip.'+side][0]=.45*wave*sign*envelope
            pose['knee.'+side][0]=-.52*max(0,-wave*sign)*envelope
            pose['arm.'+side][0]=-.37*wave*sign*envelope
        pose['body'][2]=.05*wave
    elif action=='jump':
        # anticipation -> airborne arc -> settle
        root_offset=.85*math.sin(math.pi*u)**2
        for side in ['L','R']:
            pose['hip.'+side][0]=.26*envelope;pose['knee.'+side][0]=-.45*envelope
        pose['arm.L'][2]=-.8*envelope;pose['arm.R'][2]=.8*envelope
        pose['head'][0]=.09*envelope
    elif action=='wave':
        rest=PB['arm.R'].bone.matrix_local.to_3x3()
        target=Vector((.23,0,-.30)).lerp(Vector((.35,-.06,.24)),envelope)
        pose['arm.R']=Vector((0,1,0)).rotation_difference(rest.inverted()@target).to_euler()
        pose['elbow.R'][0]=(.25+.18*wave)*envelope
        pose['head'][2]=.08*wave*envelope
    else:
        pose['body'][1]=.19*wave*envelope;pose['head'][2]=-.12*wave*envelope
        pose['arm.L'][2]=-.5*(1+wave)*envelope;pose['arm.R'][2]=.5*(1-wave)*envelope
        pose['hip.L'][0]=.14*wave*envelope;pose['hip.R'][0]=-.14*wave*envelope
    for b in PB:b.rotation_euler=pose[b.name]
    rig.location=(x,0,root_offset);bpy.context.view_layer.update()
    # Adjust world elevation to keep the lowest evaluated shoe vertex on the floor except airborne jump.
    shoes=[bpy.data.objects['Shoe L'],bpy.data.objects['Shoe R']]
    def lo(o):return min((o.matrix_world@Vector(c)).z for c in o.bound_box)
    minimum=min(lo(o) for o in shoes)
    if action!='jump':rig.location.z-=minimum
    elif minimum<0:rig.location.z-=minimum
    bpy.context.view_layer.update()
    minimum=min(lo(o) for o in shoes)
    blink=max(.12,min(1,abs((frame/p['fps']+.17)%2.8-1.25)/.10))
    for eye in eyes:
        eye.scale.z=blink;eye.keyframe_insert(data_path='scale',frame=frame)
    for b in PB:b.keyframe_insert(data_path='rotation_euler',frame=frame,group=b.name)
    rig.keyframe_insert(data_path='location',frame=frame)
    return x,minimum
bpy.ops.object.camera_add(location=(4.1,-7.3,3.25));cam=bpy.context.object;cam.name='Animated camera';sc.camera=cam
cam.data.type='ORTHO'
def cam_pose(f,x,shot):
    medium=shot['camera']=='medium'
    camera_target=Vector((x,0,1.25+0.55*rig.location.z))
    cam.location=(x+3.9,-7.4,3.2+0.55*rig.location.z);cam.rotation_euler=(camera_target-Vector(cam.location)).to_track_quat('-Z','Y').to_euler()
    cam.data.ortho_scale=(5.4 if medium else 7.0) if p['width']>=p['height'] else (4.5 if medium else 4.9)
    cam.keyframe_insert(data_path='location',frame=f);cam.keyframe_insert(data_path='rotation_euler',frame=f);cam.data.keyframe_insert(data_path='ortho_scale',frame=f)
prior=0.;minfloor=1e9;maxfloor=-1e9
for shot in p['shots']:
    for f in range(shot['start'],shot['end']+1):
        x,lo=set_pose(f,shot,prior);cam_pose(f,x,shot);minfloor=min(minfloor,lo);maxfloor=max(maxfloor,lo)
    prior=x
# Explicit shot cuts in camera size, linear per-frame animation keys.
for obj in [rig,cam,cam.data]:
    if obj.animation_data and obj.animation_data.action:
        for fc in obj.animation_data.action.fcurves:
            for k in fc.keyframe_points:k.interpolation='LINEAR'
qa={'passed':minfloor>=-1e-5,'quality':quality,'renderer':sc.render.engine,'frames_sampled':p['frames'],'min_shoe_bound_z':round(minfloor,6),'max_shoe_bound_z':round(maxfloor,6),'bone_count':len(PB),'shot_count':len(p['shots']),'limitations':['shoe bounding-box floor check at integer frames only','not full mesh collision or foot-slip certification','no automated lip sync in 3D backend']}
(root/'scene_qa.json').write_text(json.dumps(qa,indent=2))
sc.render.image_settings.file_format='FFMPEG';sc.render.ffmpeg.format='MPEG4';sc.render.ffmpeg.codec='H264';sc.render.ffmpeg.constant_rate_factor='MEDIUM'
sc.render.filepath='//animation.mp4'
sc.frame_set(1);bpy.ops.wm.save_as_mainfile(filepath=str(root/'animation.blend'))
if render and qa['passed']:
    sc.render.filepath=str(root/'silent.mp4')
    bpy.ops.render.render(animation=True)
