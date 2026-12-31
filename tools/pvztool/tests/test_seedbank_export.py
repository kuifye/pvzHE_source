"""Source seed-bank formats and case handling."""
import unittest
from pvztool.export_level_seedbank import parse_seedbank

class SeedBankExportTest(unittest.TestCase):
 def test_uppercase_preset_and_duplicate_cards(self):
  data={'Feature':[{'Name':'SeedBank','Data':{'Method':'PRESET','Packet':[{'PacketName':'PlantA'},{'PacketName':'PlantA'},{'PacketName':'PlantB'}]}}]}
  self.assertEqual(parse_seedbank(data),('Preset',['PlantA','PlantA','PlantB']))
 def test_uppercase_choose(self):
  data={'Feature':[{'Name':'SeedBank','Data':{'Method':'CHOOSE','Packet':[{'PacketName':'PlantCornpultGene'}]}}]}
  self.assertEqual(parse_seedbank(data),('Choose',['PlantCornpultGene']))
 def test_special_and_missing_not_choose(self):
  self.assertEqual(parse_seedbank({'PacketBank':{'Method':'Rain','Value':[]}}),('Rain',[]))
  self.assertEqual(parse_seedbank({}),('Unknown',[]))
 def test_original_strings_and_dicts(self):
  self.assertEqual(parse_seedbank({'PacketBank':{'Method':'Preset','Value':['PlantA',{'PacketName':'PlantB'}]}}),('Preset',['PlantA','PlantB']))
if __name__=='__main__': unittest.main()
