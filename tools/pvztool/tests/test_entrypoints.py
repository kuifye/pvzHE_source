"""Regression coverage for module relocation and configurable output paths."""
import importlib
import importlib.util
import json
from pathlib import Path
import sys
import tempfile
import unittest
sys.path.insert(0,str(Path(__file__).resolve().parents[2]))
from pvztool.animation.gen_zombie_clip_catalog import generate, c_string
from pvztool.cli import STAGES

class EntryPoints(unittest.TestCase):
    def test_registered_animation_stages_resolve(self):
        for stage, module in STAGES.items():
            with self.subTest(stage=stage):
                self.assertIsNotNone(
                    importlib.util.find_spec('pvztool.animation.' + module)
                )
    def test_legacy_imports_alias_real_modules(self):
        for name,group in [('pck_tool','formats'),('godot_res4','formats'),
                           ('ctex_dump','formats'),('parse_manifest','formats'),
                           ('anime_extract','animation'),('bake_zombie_sprites','animation')]:
            self.assertIs(importlib.import_module(name),importlib.import_module('pvztool.'+group+'.'+name))
    def test_multiple_folders_and_custom_output(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);source=root/'input';rows=[]
            for folder in ['A','B']:
                p=source/folder;p.mkdir(parents=True)
                (p/'manifest.json').write_text(json.dumps({'clips':{'Walk':{'frames':3,'events':[{'rel':1,'command':'fire','argument':'x'}]}}}),encoding='utf-8')
                rows.append(dict(file='zombies/'+folder+'/'+folder+'_Walk.png',frames=3,loop=1,fps=12))
            output=root/'nested/catalog.h'
            generate(rows,source=source,out=output)
            text=output.read_text(encoding='utf-8')
            self.assertIn('ZOMBIE_CLIP_COUNT 2',text)
            self.assertEqual(text.count('{1, "fire", "x"}'),2)
    def test_bad_event_fails_without_overwriting_output(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);(root/'A').mkdir()
            (root/'A/manifest.json').write_text(json.dumps({'clips':{'Walk':{'frames':3,'events':[{'rel':3}]}}}),encoding='utf-8')
            output=root/'catalog.h';output.write_text('previous',encoding='utf-8')
            with self.assertRaises(ValueError):generate([dict(file='zombies/A/A_Walk.png',frames=3,loop=1,fps=12)],source=root,out=output)
            self.assertEqual(output.read_text(),'previous')
    def test_c_string_preserves_non_ascii_and_control_bytes(self):
        self.assertEqual(c_string('A"\\\n'), '"A\\042\\134\\012"')
        self.assertNotIn('\\u',c_string('中'))
if __name__=='__main__':unittest.main()
