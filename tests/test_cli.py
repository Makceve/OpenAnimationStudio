import json, subprocess, sys, unittest
from pathlib import Path
from unittest.mock import patch
from animate import plan, doctor, validate
ROOT=Path(__file__).resolve().parents[1]
class CLITests(unittest.TestCase):
    def test_studio_mode_roundtrip(self):
        p=plan('Кўк робот қорда сакрайди ва салом беради',2,12,480,270,'studio')
        self.assertEqual(validate(json.loads(json.dumps(p,ensure_ascii=False))),p)
        self.assertEqual(p['quality'],'studio')
    def test_invalid_quality(self):
        with self.assertRaises(ValueError):plan('wave',quality='unknown')
    def test_old_plan_compatibility(self):
        p=plan('jump');p.pop('quality');self.assertEqual(validate(p),p)
    @patch('animate.shutil.which',return_value=None)
    def test_doctor_missing(self,mock):
        r=doctor();self.assertFalse(r['project_ready']);self.assertFalse(r['render_ready'])
    @patch('animate.subprocess.check_output',side_effect=['Blender 4.2.0','ffmpeg version 7','ffprobe version 7'])
    @patch('animate.shutil.which',return_value='/fake')
    def test_doctor_old_blender(self,mock,execute):
        self.assertFalse(doctor()['render_ready'])
    def test_plan_cli_without_output(self):
        p=subprocess.run([sys.executable,str(ROOT/'animate.py'),'wave','--plan-only'],capture_output=True,text=True,check=True)
        self.assertEqual(json.loads(p.stdout)['shots'][0]['action'],'wave')
    def test_examples(self):
        for example in json.loads((ROOT/'examples/prompts.json').read_text(encoding='utf-8')):
            with self.subTest(example=example['name']):
                p=plan(example['prompt'])
                self.assertEqual([s['action'] for s in p['shots']],example['actions'])
                self.assertEqual(p['environment'],example['environment'])
if __name__=='__main__':unittest.main()
