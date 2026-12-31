import tempfile
import unittest
from pathlib import Path
import numpy as np
from PIL import Image
from pvztool.release_slim import optimize, rgba_error

class SlimReleaseTests(unittest.TestCase):
    def test_transparent_padding_and_frame_dimensions_survive(self):
        with tempfile.TemporaryDirectory() as directory:
            root=Path(directory);src=root/'Gradient__part000.png';dst=root/'result.png'
            y,x=np.mgrid[:32,:64]
            pixels=np.empty((32,64,4),dtype=np.uint8)
            pixels[:,:,0]=x*4;pixels[:,:,1]=y*8;pixels[:,:,2]=64;pixels[:,:,3]=255
            pixels[:4,:,3]=0
            Image.fromarray(pixels,'RGBA').save(src,compress_level=0)
            result=optimize((str(src),[str(dst)]))
            self.assertEqual(result['kind'],'palette')
            with Image.open(dst) as output:
                self.assertEqual(output.size,(64,32))
                self.assertTrue(np.all(np.asarray(output.convert('RGBA'))[:4,:,3]==0))
            self.assertLess(dst.stat().st_size,src.stat().st_size)

    def test_non_animation_art_stays_byte_identical(self):
        with tempfile.TemporaryDirectory() as directory:
            root=Path(directory);src=root/'button.png';dst=root/'result.png'
            Image.new('RGBA',(8,8),(40,80,120,255)).save(src)
            optimize((str(src),[str(dst)]))
            self.assertEqual(src.read_bytes(),dst.read_bytes())

    def test_alpha_ghost_is_rejected(self):
        clear=Image.new('RGBA',(4,4),(10,20,30,0))
        ghost=Image.new('RGBA',(4,4),(10,20,30,1))
        self.assertEqual(rgba_error(clear,ghost)[0],999.)

if __name__=='__main__':unittest.main()
