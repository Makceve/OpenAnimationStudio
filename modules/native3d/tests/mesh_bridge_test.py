"""Native importer regression: actual exported coordinates, validated input rejection."""
import json,struct,subprocess,tempfile,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
class MeshBridgeTests(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory();self.p=Path(self.temp.name)
        self.mesh=self.p/'t.oasmesh'
        self.mesh.write_bytes(b'OASMESH1'+struct.pack('<2I',3,1)+b''.join(struct.pack('<6f',*c,0,0,1) for c in [(0,0,0),(1,0,0),(0,1,0)])+struct.pack('<3I',0,1,2))
    def tearDown(self):self.temp.cleanup()
    def run_layout(self,name='t.oasmesh',flag='ok'):
        o={'type':'mesh','name':'triangle','material':'test','mesh_file':name,
           'matrix':[2,0,0,1,0,3,0,2,0,0,1,3],'normal_matrix':[.5,0,0,0,1/3,0,0,0,1]}
        l={'schema':'sceneforge-1','camera':{'eye':[3,-4,6],'target':[1,2,3],'fov':45},
          'materials':[{'name':'test','rgb':[150,100,30]}],'lights':[],'objects':[o]}
        f=self.p/'layout.json';f.write_text(json.dumps(l))
        return subprocess.run([str(ROOT/'sceneforge'),'--layout',str(f),'--out',str(self.p/flag),'--geometry-only','1'],capture_output=True,text=True)
    def test_transform(self):
        r=self.run_layout();self.assertEqual(r.returncode,0,r.stderr)
        obj=(self.p/'ok/model/scene.obj').read_text()
        v=[tuple(map(float,l.split()[1:])) for l in obj.splitlines() if l.startswith('v ')]
        self.assertEqual(v,[(1.,2.,3.),(3.,2.,3.),(1.,5.,3.)])
    def test_path_outside_directory(self):
        self.assertNotEqual(self.run_layout('../t.oasmesh','bad').returncode,0)
    def test_corrupt_header(self):
        self.mesh.write_bytes(b'corrupt');self.assertNotEqual(self.run_layout(flag='bad').returncode,0)
    def test_invalid_triangle(self):
        raw=self.mesh.read_bytes();self.mesh.write_bytes(raw[:-4]+struct.pack('<I',10))
        self.assertNotEqual(self.run_layout(flag='bad').returncode,0)
if __name__=='__main__':unittest.main()
