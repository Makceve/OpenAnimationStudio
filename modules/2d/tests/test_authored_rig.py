import json,tempfile,copy,unittest
from pathlib import Path
from adapters.svg_live2d_bridge import authored_rig
BASE=Path(__file__).resolve().parents[1]/'examples/vector_bridge'
class RigTests(unittest.TestCase):
    def test_authored_native_rig(self):
        source=BASE/'arm.svgrig.json';before=source.read_bytes();spec=json.loads((BASE/'arm_spec.json').read_text())
        with tempfile.TemporaryDirectory() as temp:
            p=Path(temp)/'new.json';r=authored_rig(source,spec,p)
            self.assertEqual(r['bone_count'],1);self.assertEqual(r['skin_count'],1)
            j=json.loads(p.read_text());self.assertEqual(j['animation']['tracks']['wave'][1],[1,1])
            self.assertEqual(before,source.read_bytes())
            with self.assertRaises(FileExistsError):authored_rig(source,spec,p)
    def test_invalid_weight(self):
        spec=json.loads((BASE/'arm_spec.json').read_text());spec['skins'][0]['vertexWeights'][0]={'missing':1}
        with tempfile.TemporaryDirectory() as temp:
            p=Path(temp)/'new.json'
            with self.assertRaises(ValueError):authored_rig(BASE/'arm.svgrig.json',spec,p)
            self.assertFalse(p.exists())
if __name__=='__main__':unittest.main()
