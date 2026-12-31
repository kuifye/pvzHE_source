import sys, unittest
from pathlib import Path
from PIL import Image
sys.path.insert(0, str(Path(__file__).resolve().parent))
from anime_extract import raster_frame, render_detached_piece, diff_piece

class Atlas:
    def layer(self, page):
        im = Image.new('RGBA', (8, 4), 'blue')
        im.paste(Image.new('RGBA', (4, 4), 'red'), (4, 0))
        return im

class DetachedLayers(unittest.TestCase):
    def setUp(self):
        self.props = dict(frameOffsets=[0], frameCounts=[2], sliceMediaIds=[0,1],
            sliceDrawOrders=[0,0], sliceTransforms=[1,0,0,1,0,0, 1,0,0,1,0,0],
            sliceAlpha=[1,1], sliceLayerIds=[0,1])
        self.args=(self.props, Atlas(), 0, [(0,0,4,4),(4,0,4,4)], [0,0], 0,0,8,8)
    def test_opaque_overlap_keeps_entire_limb(self):
        full=raster_frame(*self.args)
        body=raster_frame(*self.args, drop_layers={1})
        self.assertIsNone(diff_piece(full,body))
        piece,box=render_detached_piece(*self.args, layers={1})
        self.assertEqual(box,(0,0,4,4))
        self.assertEqual(piece.getpixel((2,2)),(255,0,0,255))
    def test_transform_and_canvas_coordinates(self):
        self.props['sliceTransforms'][10:12]=[2,3]
        piece,box=render_detached_piece(*self.args, layers={1})
        self.assertEqual(box,(2,3,6,7))
    def test_variant_media_and_hidden_layers(self):
        green=Image.new('RGBA',(4,4),'green')
        piece,box=render_detached_piece(*self.args,layers={1},media_override={1:green})
        self.assertEqual(piece.getpixel((1,1)),(0,128,0,255))
        self.assertIsNone(render_detached_piece(*self.args,layers={1},drop_layers={1}))
        self.assertIsNone(render_detached_piece(*self.args,layers=set()))
    def test_missing_layer_ids_fails_explicitly(self):
        del self.props["sliceLayerIds"]
        with self.assertRaises(ValueError):
            render_detached_piece(*self.args,layers={1})
    def test_alpha_is_preserved(self):
        self.props['sliceAlpha'][1]=0.5
        piece,_=render_detached_piece(*self.args,layers={1})
        self.assertEqual(piece.getpixel((1,1))[3],127)

if __name__=='__main__': unittest.main()
