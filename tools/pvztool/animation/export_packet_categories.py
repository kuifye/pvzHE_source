"""Export packet-bank category membership from the game PCK."""
import argparse,json
from pathlib import Path
from pvztool.formats.pck_tool import Pck

def main():
 p=argparse.ArgumentParser();p.add_argument('--pck',required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
 pack=Pck(a.pck);entry=pack.find('Asset/Config/PacketBank/PacketBankResource.json')
 data=json.loads(pack.read(entry))
 def expand(name, stack=()):
  if name in stack: raise ValueError('include cycle '+name)
  item=data[name]; out={}
  for included in item.get('Include',[]):
   for cat,values in expand(included,stack+(name,)).items():out.setdefault(cat,[]).extend(values)
  for cat,values in item.get('Category',{}).items():out.setdefault(cat,[]).extend(values)
  return out
 lines=['/* Generated from PacketBankResource.json; do not edit. */','static const PacketCategoryEntry PACKET_CATEGORY_ENTRIES[] = {']
 count=0
 for bank in data:
  for category,names in expand(bank).items():
   seen=set()
   for name in names:
    if not name.startswith('Plant') or name in seen:continue
    seen.add(name);lines.append('    {%s, %s, %s},' % (json.dumps(bank),json.dumps(category),json.dumps(name)));count+=1
 lines.append('};');a.output.write_text('\n'.join(lines)+'\n',encoding='utf8');print('entries',count)
if __name__=='__main__':main()
