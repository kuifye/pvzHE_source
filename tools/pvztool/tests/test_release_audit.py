import tempfile,unittest,zipfile,json
from pathlib import Path
from PIL import Image
from pvztool.release_audit import audit
from pvztool.sprite_pack import pack
class ReleaseAudit(unittest.TestCase):
 def test_complete_loose_and_packed_references_then_corruption(self):
  with tempfile.TemporaryDirectory() as d:
   root=Path(d)/"repo";out=Path(d)/"release";data=out/"PVZH"
   code=root/"native/src/audio";code.mkdir(parents=True);out.mkdir()
   (code/"sfx_pcm_table.h").write_text('#define SFX_PCM_BYTES 4\nstatic X x[]={{"Plant",0,2}};')
   (code/"fixture.c").write_text('char*p="app0:assets/game/test.png"; X x={"zombies/Test/Walk.png",4}; char*q="zombies/ZombieNormalThreePeater/%.*s__planthead.png"; X y={"zombies/screendoor/Walk1.png",4}; void f(){audio_sfx_play("Plant");audio_bgm_play("Title");}')
   assets=data/"assets/game";assets.mkdir(parents=True)
   Image.new("RGBA",(4,1),(20,30,40,255)).save(assets/"test.png")
   page=assets/"zombies/Test/Walk__part000.png";page.parent.mkdir(parents=True);Image.new("RGBA",(4,1),"green").save(page)
   overlay=assets/"zombies/ZombieNormalThreePeater/Zombie_Head__planthead__part000.png";overlay.parent.mkdir(parents=True);Image.new("RGBA",(4,1),"green").save(overlay)
   for layer in ["shield","shield_front","armor_screendoor"]:
    split=assets/("zombies/screendoor/Walk1__"+layer+"__part000.png");split.parent.mkdir(parents=True,exist_ok=True);Image.new("RGBA",(4,1),"green").save(split)
   pcm=assets/"audio/sfx_pcm/sfx.pcm";pcm.parent.mkdir(parents=True);pcm.write_bytes(bytes(4))
   bgm=assets/"audio/bgm/Title.mp3";bgm.parent.mkdir();bgm.write_bytes(b"fixture, existence only")
   with zipfile.ZipFile(out/"pvzhyb.vpk","w") as z:z.writestr("eboot.bin",b"fixture")
   for packed in [False,True]:
    if packed:pack(data,True)
    report=audit(root,out)
    for key in ['missing_references','missing_animation_pages','missing_app0_files','png_errors','missing_sfx','missing_bgm']:self.assertEqual(report[key],[])
   bgm.unlink();self.assertEqual(audit(root,out)['missing_bgm'],['Title'])
   pak=data/"sprite_pages.pak";b=bytearray(pak.read_bytes());b[-1]^=1;pak.write_bytes(b)
   with self.assertRaises(AssertionError):audit(root,out)
if __name__=="__main__":unittest.main()
