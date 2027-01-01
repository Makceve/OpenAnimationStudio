import json, tempfile, unittest
from pathlib import Path
from adapters.svg_live2d_bridge import *
from xml.etree import ElementTree as ET

class Bridge(unittest.TestCase):
    def setUp(self):
        self.d=tempfile.TemporaryDirectory(); self.p=Path(self.d.name)
        self.svg=self.p/'test.svg'
        self.svg.write_text('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100"><defs><linearGradient id="paint"><stop stop-color="#fff"/></linearGradient></defs><g id="body" transform="translate(3 4)"><g id="sleeve"><path d="M0 0L20 2L10 5Z" fill="url(#paint)"/></g><g id="eye"><circle cx="10" cy="5" r="1"/></g></g></svg>')
    def tearDown(self): self.d.cleanup()
    def test_mapping_and_roundtrip(self):
        before=self.svg.read_bytes()
        p=self.p/'rig.json';m=self.p/'map.json';out=self.p/'roundtrip.svg'
        info=write_project(self.svg,{'arm':'sleeve','eye_L':'eye'},p,m)
        self.assertEqual(info['mapping']['arm']['ancestors'],('svg','body'))
        self.assertFalse(info['native_rig_authored'])
        export_source(p,out)
        self.assertEqual(read_svg(self.svg)[:2],read_svg(out)[:2])
        self.assertEqual(self.svg.read_bytes(),before)
        with self.assertRaises(FileExistsError):export_source(p,out)
    def test_missing_duplicate_mapping(self):
        for map in [{'arm':'bad'},{'one':'body','two':'body'}]:
            with self.assertRaises(ValueError):prepare_svg(self.svg,map)
    def test_active_svg_blocked(self):
        for x in ['<script/>','<image href="https://example.org/a"/>','<g onclick="alert(1)"/>','<g id="z"/><g id="z"/>']:
            self.svg.write_text('<svg viewBox="0 0 100 100">'+x+'</svg>')
            with self.assertRaises(ValueError):read_svg(self.svg)
    def test_independent_checks(self):
        def clean(n,t):return dict(heel=(0,10),ball=(2,10),toe=(3,10))
        def toe(n,t):return dict(heel=(0,10),ball=(2,10),toe=(3,10+2*(abs(t-.25)<.001)))
        def slide(n,t):return dict(heel=(t,10),ball=(2+t,10),toe=(3+t,10))
        for f,d,p in [(clean,False,False),(toe,False,True),(slide,True,False)]:
            r=audit_feet(f,{'left':[(0,1)]},1,10,fps=2,oversample=4)
            self.assertEqual(r['peak']['drift']['error']>.1,d)
            self.assertEqual(r['peak']['penetration']['error']>.1,p)
            self.assertEqual(r['passed'],not(d or p))
    def test_unresolved_fails(self):
        r=audit_feet(lambda n,t:{}, {'left':[(0,1)]},1,10)
        self.assertFalse(r['passed'])
    def test_checkout_not_trusted(self):
        with self.assertRaises(PermissionError):upstream_cli('.', 'info','x')
if __name__=='__main__':unittest.main()
