"""World-space support outline shared by renderer and subframe contact QA.

The renderer draws a circular cap and a horizontal shoe ellipse; checking
the IK endpoint alone does not check the drawn contour. Coordinates y-down.
This checks a specified horizontal floor, not arbitrary surfaces.
"""
import math
from rig2d import frame, RigLibrary, mag, sub

def geometry(p,name):
    h=p['height']; limb=p['limbs'][name]
    width=max(5,int(h*.055)); ex,ey=limb['end']
    x=ex+(-3 if name.endswith('L') else 4)
    return {'width':width, 'shoe_outer':(x,ey-1,h*.06,h*.033),
            'shoe_inner':(x,ey-2,h*.047,h*.025),
            'capsule_ymax':max(limb[k][1] for k in ('base','joint','end'))+(width+5)/2}

def sole_bottom(p,name):
    g=geometry(p,name)
    return max(g['capsule_ymax'],g['shoe_outer'][1]+g['shoe_outer'][3])

def floor_report(scene,lib=None):
    """Explicit floor only. Check all render and quarter-frame samples, even offscreen."""
    if 'floor_y' not in scene:return {'enabled':False,'passed':True,'reason':'no explicit world-space floor_y'}
    floor=float(scene['floor_y']); tol=float(scene.get('floor_tolerance',.75))
    if not math.isfinite(floor) or not math.isfinite(tol) or tol<0:raise ValueError('invalid floor settings')
    hz=scene['fps']*4; lib=lib or RigLibrary(); n=round(scene['duration']*scene['fps'])*4
    worst_pen={'px':0.0};worst_drift={'px':0.0};worst_gap={'px':0.0};counts={};errors=[]
    actors={a['id']:a for a in scene['actors']}
    def record(kind,who,limb,t,value):
        counts[kind]=counts.get(kind,0)+1
        if len(errors)<250:errors.append({'kind':kind,'actor':who,'limb':limb,'time':round(t,6),'px':round(value,6)})
    times={i/hz for i in range(n)}
    for a in scene["actors"]:
        for c in a.get("contacts",[]):
            if c["type"]=="plant":
                times.update(float(x) for x in (c["start"],c["end"]) if 0<=x<scene["duration"])
    for t in sorted(times):
        for p in frame(scene,t,lib)['actors']:
            a=actors[p['id']]
            for limb in ('footL','footR'):
                bot=sole_bottom(p,limb);penetration=max(0.,bot-floor)
                if penetration>worst_pen['px']:worst_pen={'px':penetration,'actor':p['id'],'limb':limb,'time':t}
                if penetration>tol:record('sole_penetration',p['id'],limb,t,penetration)
                for c in a.get('contacts',[]):
                    if c['type']=='plant' and c['limb']==limb and c['start']<=t<c['end']:
                        drift=mag(sub(p['limbs'][limb]['end'],c['target']))
                        gap=max(0.,floor-bot)
                        if drift>worst_drift['px']:worst_drift={'px':drift,'actor':p['id'],'limb':limb,'time':t}
                        if gap>worst_gap['px']:worst_gap={'px':gap,'actor':p['id'],'limb':limb,'time':t}
                        if drift>scene.get('contact_tolerance',.75):record('plant_subframe_drift',p['id'],limb,t,drift)
                        if gap>tol:record('plant_floor_gap',p['id'],limb,t,gap)
    return {'enabled':True,'passed':not counts,'sample_hz':hz,'sample_count':len(times),'counts':counts,
            'worst_penetration':worst_pen,'worst_drift':worst_drift,'worst_gap':worst_gap,'errors':errors,
            'scope':'Analytic capsule/shoe contour in y-down world space; finite 4x sampling, horizontal floor only. Does not certify arbitrary mesh collisions.'}
