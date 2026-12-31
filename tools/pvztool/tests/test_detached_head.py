"""Detached head must retain face pixels under a hidden moustache layer."""
import unittest
from PIL import Image
from pvztool.animation.anime_extract import render_detached_piece, raster_frame

class Atlas:
    def __init__(self):
        self.image=Image.new('RGBA',(8,4),(0,0,0,0))
        self.image.paste((80,160,90,255),(0,0,4,4))
        self.image.paste((20,20,20,255),(4,0,8,4))
    def layer(self, index): return self.image

class DetachedHead(unittest.TestCase):
    def test_hidden_moustache_keeps_underlying_face(self):
        props={'frameOffsets':[0], 'frameCounts':[2], 'sliceMediaIds':[0,1],
            'sliceDrawOrders':[0,0], 'sliceLayerIds':[7,23], 'sliceAlpha':[1,1],
            'sliceTransforms':[1,0,0,1,0,0, 1,0,0,1,0,0]}
        rects=[(0,0,4,4),(4,0,4,4)]; pages=[0,0]; atlas=Atlas()
        visible=raster_frame(props,atlas,0,rects,pages,0,0,4,4,drop_layers={23})
        piece,bbox=render_detached_piece(props,atlas,0,rects,pages,0,0,4,4,{7,23},drop_layers={23})
        self.assertEqual(bbox,(0,0,4,4))
        self.assertEqual(piece.getpixel((2,2)),(80,160,90,255))
        self.assertEqual(piece.tobytes(),visible.tobytes())
