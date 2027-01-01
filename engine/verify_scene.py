"""Run inside Blender on an actual generated .blend file: inspect every integer frame."""
import bpy,json,sys
from mathutils import Vector
from bpy_extras.object_utils import world_to_camera_view
from pathlib import Path
s=bpy.context.scene; rig=next(o for o in s.objects if o.type=='ARMATURE')
objects=[o for o in s.objects if o.parent==rig and o.type=='MESH']
bounds=[1.,1.,0.,0.];floor=1000;bad=[]
for f in range(s.frame_start,s.frame_end+1):
    s.frame_set(f)
    pts=[world_to_camera_view(s,s.camera,o.matrix_world@Vector(c)) for o in objects for c in o.bound_box]
    xlo,ylo,xhi,yhi=min(v.x for v in pts),min(v.y for v in pts),max(v.x for v in pts),max(v.y for v in pts)
    bounds=[min(bounds[0],xlo),min(bounds[1],ylo),max(bounds[2],xhi),max(bounds[3],yhi)]
    if min(xlo,ylo)<0 or max(xhi,yhi)>1:bad.append(f)
    shoes=[bpy.data.objects['Shoe L'],bpy.data.objects['Shoe R']]
    floor=min(floor,min((o.matrix_world@Vector(c)).z for o in shoes for c in o.bound_box))
r={'reopened':True,'bones':len(rig.pose.bones),'sampled_frames':s.frame_end-s.frame_start+1,'normalized_camera_bounds':[round(x,5) for x in bounds],'clipped_frames':bad,'minimum_shoe_z':round(floor,6),'passed':not bad and floor>=-1e-5}
out=Path(sys.argv[-1]);out.write_text(json.dumps(r,indent=2));print(json.dumps(r))
if not r['passed']:raise RuntimeError('floor or camera analysis failed')
