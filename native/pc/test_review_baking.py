from pathlib import Path
import sys,tempfile,json,hashlib
from PIL import Image
R=Path(__file__).resolve().parents[2];sys.path.insert(0,str(R/'tools'))
from pvztool.animation.rebake_normal_variants import prepare_reviewed
from pvztool.animation.bake_zombie_front_hands import dependency_masters
with tempfile.TemporaryDirectory() as temp:
 root=Path(temp);source=root/'source';old=root/'old';out=root/'out';name='ZombieNormal'
 (source/name).mkdir(parents=True);(old/name).mkdir(parents=True)
 base=name+'_Walk1.png';armor=name+'_Walk1__armor_bucket_stage0.png'
 raw=Image.new('RGBA',(24,12))
 for i,color in enumerate([(220,10,10,255),(10,220,10,255),(10,10,220,255)]):raw.paste(Image.new('RGBA',(8,12),color),(i*8,0))
 for file in [base,armor]:raw.save(source/name/file)
 Image.new('RGBA',(12,6),'white').save(old/name/base)
 Image.new('RGBA',(11,5),'black').save(old/name/armor)
 # Existing derivatives must never be interpreted as input strip masters.
 for file in [armor.replace('.png','__part000.png'),armor.replace('.png','__part000__part000.png')]:Image.new('RGBA',(4,6)).save(old/name/file)
 before={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in (old/name).glob('*.png')}
 assert set(dependency_masters(old/name/base))=={old/name/base,old/name/armor}
 (source/name/'manifest.json').write_text(json.dumps({'clips':{'Walk1':{'strip':name+'/'+base,'frames':3}},'armor':{'strip':name+'/'+armor,'frames':3}}))
 prepare_reviewed(source,old,out,name,'normal')
 hashes={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in out.rglob('*.png')}
 assert len(hashes)==4
 prepare_reviewed(source,old,out,name,'normal')
 assert hashes=={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in out.rglob('*.png')}
 for p in out.rglob('*.png'):
  with Image.open(p) as im:assert im.size==(12,6)
 assert before=={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in (old/name).glob('*.png')}
 try:prepare_reviewed(source,old,old/name,name,'normal')
 except ValueError:pass
 else:raise AssertionError('production output accepted')
 print('PASS fractional old armor normalized to body cells, original inputs preserved, repeatable outputs, page masters excluded and output isolation')
