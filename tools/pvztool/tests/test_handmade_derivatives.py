import copy,unittest
from pvztool.animation.zombie_handmade import validate_production_variants
class HandmadeDerivatives(unittest.TestCase):
 def setUp(self):
  self.manifest={'files':[{'target':'native/assets/master.png','kind':'sprite','sha256':'a'*64}]}
  self.overlay={'schema':1,'reason':'existing HD baseline','entries':[{'target':'native/assets/master.png','original_sha256':'a'*64,'sha256':'b'*64,'original_size':[100,100],'size':[200,200]}]}
 def test_exact_link_and_no_overlay(self):
  self.assertEqual(validate_production_variants(self.manifest,self.overlay),{'native/assets/master.png':'b'*64})
  self.assertEqual(validate_production_variants(self.manifest,None),{})
 def test_reject_unknown_original_downscale_duplicate_and_invalid_hash(self):
  for field,value in [('target','arbitrary.png'),('original_sha256','c'*64),('size',[99,200]),('sha256','invalid')]:
   with self.subTest(field=field):
    bad=copy.deepcopy(self.overlay);bad['entries'][0][field]=value
    with self.assertRaises(ValueError):validate_production_variants(self.manifest,bad)
  bad=copy.deepcopy(self.overlay);bad['entries']*=2
  with self.assertRaises(ValueError):validate_production_variants(self.manifest,bad)
if __name__=='__main__':unittest.main()
