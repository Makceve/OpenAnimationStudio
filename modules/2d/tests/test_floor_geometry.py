import copy,json,sys,unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from rig2d import RigLibrary,frame
from foot_geometry import floor_report,sole_bottom
from quality2d import check
from render2d import Studio
BASE=Path(__file__).resolve().parents[1]
ORIG=json.loads((BASE/'examples/demo.json').read_text())
ORIG.update(width=960,height=540,fps=24); ORIG['actors'][0]['height']=160
def fixture():
    s=copy.deepcopy(ORIG);s.update(duration=1.,floor_y=445.,floor_tolerance=.75,camera=[[0,[480,270,1]]],props=[])
    a=s['actors'][0];s['actors']=[a];a['root']=[[0,[300,445.]]];a['tilt']=[];a['squash']=[];a['motion']=[];a['contacts']=[];a['targets']={}
    p=frame(s,0,RigLibrary())['actors'][0]
    for foot in ['footL','footR']:
        e=p['limbs'][foot]['end'];e=[e[0],e[1]-(sole_bottom(p,foot)-s['floor_y'])]
        a['targets'][foot]=[[0,e]];a['contacts'].append({'type':'plant','limb':foot,'start':0,'end':1.,'target':e})
    return s
class Tests(unittest.TestCase):
    def test_legacy_unchanged(self):self.assertFalse(floor_report(ORIG)['enabled'])
    def test_clean(self):
        s=fixture();r=check(s);self.assertTrue(r['passed'],r['errors'][:3]);self.assertEqual(r['floor']['sample_hz'],96)
        im,_=Studio(s).project(0);self.assertEqual(im.size,(960,540))
    def test_endpoint_passes_outline_fails(self):
        s=fixture();s['actors'][0]['contacts'][0]['target'][1]+=4
        r=check(s);self.assertIn('sole_penetration',r['counts']);self.assertLess(r['floor']['worst_drift']['px'],1e-5)
    def test_between_output_frames(self):
        s=fixture();a=s['actors'][0];c=a['contacts'].pop(0);t=c['target'];a['targets']['footL']=[[0,t],[1/48,[t[0],t[1]+4]],[1/24,t],[1,t]]
        r=check(s);self.assertIn('sole_penetration',r['counts']);self.assertEqual(r['floor']['worst_penetration']['time'],1/48)
    def test_gap(self):
        s=fixture();s['actors'][0]['contacts'][0]['target'][1]-=5
        r=check(s);self.assertIn('plant_floor_gap',r['counts'])
if __name__=='__main__':unittest.main(verbosity=2)
