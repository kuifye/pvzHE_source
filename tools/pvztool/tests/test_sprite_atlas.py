"""Round-trip trimmed frames and check their original canvas offsets."""
import json
import os
import shutil
import subprocess
import struct
import zlib
from pathlib import Path
import tempfile
import unittest
from PIL import Image
from pvztool.animation.pack_sprite_atlas import pack_clip
from pvztool.paths import ROOT

class AtlasTests(unittest.TestCase):
    def test_trim_offsets_empty_frames_and_page_rollover(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp); src=root/'assets'/'zombies'/'Normal'; src.mkdir(parents=True)
            strip=Image.new('RGBA',(40,10))
            strip.putpixel((3,4),(10,20,30,255))
            strip.putpixel((2,4),(200,100,50,0))
            strip.putpixel((10+8,9),(90,80,70,100))
            strip.putpixel((20+2,1),(20,120,50,200))
            strip.save(src/'Walk__part000.png')
            last=Image.new('RGBA',(10,10)); last.putpixel((9,9),(1,2,3,255)); last.save(src/'Walk__part001.png')
            pages,frames=pack_clip(root/'assets','zombies/Normal/Walk.png',5,root/'out',size=4)
            self.assertEqual((pages,frames),(4,5))
            data=json.loads((root/'out'/'frames.json').read_text())
            self.assertEqual(data['frame_canvas'],[10,10])
            self.assertEqual((data['frames'][0]['offset_x'],data['frames'][0]['offset_y']),(3,4))
            self.assertEqual(data['frames'][3]['atlas'],-1)
            first=data['frames'][0]
            with Image.open(root/'out'/'atlas_000.png') as atlas:
                self.assertEqual(atlas.getpixel((first['x']-1,first['y'])),(200,100,50,0))
            self.assertEqual((data['frames'][4]['offset_x'],data['frames'][4]['offset_y']),(9,9))

    @unittest.skipUnless(shutil.which(os.environ.get('CC','cc')), 'C compiler unavailable')
    def test_c_reader_and_mirror_position(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp); src=root/'assets'/'zombies'/'Normal'; src.mkdir(parents=True)
            image=Image.new('RGBA',(10,10)); image.putpixel((3,4),(20,30,40,255))
            image.save(src/'Walk__part000.png')
            pack_clip(root/'assets','zombies/Normal/Walk.png',1,root/'out',size=16)
            binary=(root/'out'/'frames.bin').read_bytes()
            expected=struct.unpack_from('<I',binary,14)[0]
            png=(root/'out'/'atlas_000.png').read_bytes()
            self.assertEqual(expected,zlib.crc32(png))
            self.assertNotEqual(expected,zlib.crc32(png+b'corrupted'))
            probe=r"""
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "sprite_atlas.h"
int main(int argc,char **argv) {
    (void)argc; FILE *file=fopen(argv[1],"rb"); assert(file);
    unsigned char data[256]; size_t n=fread(data,1,sizeof(data),file); fclose(file);
    SpriteAtlas atlas; SpriteAtlasFrame frame; float x,y;
    assert(sprite_atlas_open(&atlas,data,n)); assert(atlas.count==1 && atlas.canvas_w==10 && atlas.page_count==1);
    assert(sprite_atlas_page_crc32(&atlas,0)!=0);
    assert(sprite_atlas_frame(&atlas,0,&frame)); assert(frame.w==1 && frame.offset_x==3 && frame.offset_y==4);
    sprite_atlas_position(&frame,100,50,2,2,&x,&y); assert(x==106 && y==58);
    sprite_atlas_position(&frame,100,50,-2,2,&x,&y); assert(x==94 && y==58);
    assert(!sprite_atlas_open(&atlas,data,n-1));
    data[atlas.frame_offset+6]=100; assert(!sprite_atlas_open(&atlas,data,n));
    return 0;
}
"""
            (root/'probe.c').write_text(probe)
            subprocess.run([os.environ.get('CC','cc'),'-std=c11','-Wall','-Werror','-I',str(ROOT/'native/src/animation'),str(root/'probe.c'),str(ROOT/'native/src/animation/sprite_atlas.c'),'-o',str(root/'probe')],check=True)
            subprocess.run([str(root/'probe'),str(root/'out'/'frames.bin')],check=True)

    @unittest.skipUnless(shutil.which(os.environ.get('CC','cc')), 'C compiler unavailable')
    def test_c_reader_accepts_multiple_pages_and_empty_frame(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp); src=root/'assets'/'zombies'/'Normal'; src.mkdir(parents=True)
            strip=Image.new('RGBA',(40,10))
            for frame in (0,1,2): strip.putpixel((frame*10+3,4),(30,60,90,255))
            strip.save(src/'Walk__part000.png')
            last=Image.new('RGBA',(10,10)); last.putpixel((3,4),(30,60,90,255));last.save(src/'Walk__part001.png')
            pack_clip(root/'assets','zombies/Normal/Walk.png',5,root/'out',size=4)
            probe=r"""
#include <assert.h>
#include <stdio.h>
#include "sprite_atlas.h"
int main(int argc,char **argv) {
    (void)argc; FILE *f=fopen(argv[1],"rb"); assert(f); unsigned char data[256];
    size_t n=fread(data,1,sizeof(data),f);fclose(f);SpriteAtlas a;SpriteAtlasFrame frame;
    assert(sprite_atlas_open(&a,data,n));assert(a.page_count==4 && a.count==5);
    for(unsigned i=0;i<3;i++) {assert(sprite_atlas_frame(&a,i,&frame));assert(frame.atlas==(int)i);}
    assert(sprite_atlas_frame(&a,3,&frame) && frame.atlas==-1);
    assert(sprite_atlas_frame(&a,4,&frame) && frame.atlas==3);
    data[a.frame_offset]=5;assert(!sprite_atlas_open(&a,data,n));
    return 0;
}
"""
            (root/'probe.c').write_text(probe)
            subprocess.run([os.environ.get('CC','cc'),'-std=c11','-Wall','-Werror','-I',str(ROOT/'native/src/animation'),str(root/'probe.c'),str(ROOT/'native/src/animation/sprite_atlas.c'),'-o',str(root/'probe')],check=True)
            subprocess.run([str(root/'probe'),str(root/'out'/'frames.bin')],check=True)
