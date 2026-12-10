"""Extract the original WWM shop pages and transaction stages."""
import argparse,json
from pathlib import Path
from pvztool.formats.pck_tool import Pck

def main():
 p=argparse.ArgumentParser();p.add_argument('--pck',required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();pack=Pck(a.pck)
 entries=[e for e in pack.entries if e['path']=='Asset/Config/Shop/WWM/WWMShop.json']
 if len(entries)!=1:raise ValueError('expected exactly one original WWMShop.json')
 shop=json.loads(pack.read(entries[0]));lines=['/* Generated from original WWMShop.json; do not edit. */','static const ShopStage SHOP_STAGES[] = {'];count=0
 for page,group in enumerate(shop.get('Page',[])):
  for item,product in enumerate(group.get('Item',[])):
   for stage,row in enumerate(product.get('Stage',[])):
    def q(k):return json.dumps(str(row.get(k,'')),ensure_ascii=True)
    vals=(page,item,stage,json.dumps(product.get('Type','')),q('SaveKey'),q('Texture'),q('Describe'),q('NpcTalk'),q('Type'),int(row.get('Cost',0)),int(row.get('OpenMinNum',0)),int(row.get('OpenMaxNum',0)),int(row.get('AddNum',0)))
    lines.append('    {%d,%d,%d,%s,%s,%s,%s,%s,%s,%d,%d,%d,%d},'%vals);count+=1
 lines.append('};');a.output.write_text('\n'.join(lines)+'\n',encoding='utf8');print('pages',len(shop['Page']),'stages',count)
if __name__=='__main__':main()
