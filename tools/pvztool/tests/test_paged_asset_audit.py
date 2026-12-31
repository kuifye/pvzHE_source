"""The page audit must detect missing and geometrically inconsistent files."""
from pathlib import Path
import tempfile
import unittest
from PIL import Image
from pvztool.animation.audit_paged_assets import audit, audit_aligned_layers

class PagedAuditTests(unittest.TestCase):
    def test_page_geometry_and_missing_files(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp); folder=root/'zombies'/'Normal'; folder.mkdir(parents=True)
            catalog={'zombies/Normal/Walk.png':5}
            Image.new('RGBA',(40,20)).save(folder/'Walk__part000.png')
            pages,errors=audit(root,catalog)
            self.assertEqual(pages,1)
            self.assertEqual(len(errors),1)
            Image.new('RGBA',(10,20)).save(folder/'Walk__part001.png')
            self.assertEqual(audit(root,catalog),(2,[]))
            Image.new('RGBA',(11,20)).save(folder/'Walk__part001.png')
            self.assertTrue(audit(root,catalog)[1])
            Image.new('RGBA',(41,20)).save(folder/'Walk__part000.png')
            self.assertTrue(audit(root,catalog)[1])

    def test_overlay_canvas_must_match_body(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp); folder=root/'zombies'/'Normal'; folder.mkdir(parents=True)
            Image.new('RGBA',(40,20)).save(folder/'Walk__part000.png')
            Image.new('RGBA',(40,20)).save(folder/'Walk__armor_cone__part000.png')
            self.assertEqual(audit_aligned_layers(root,'zombies/Normal/Walk.png',4,['armor_cone']),[])
            Image.new('RGBA',(44,20)).save(folder/'Walk__armor_cone__part000.png')
            self.assertTrue(audit_aligned_layers(root,'zombies/Normal/Walk.png',4,['armor_cone']))
            self.assertTrue(audit_aligned_layers(root,'zombies/Normal/Walk.png',4,['shield']))
