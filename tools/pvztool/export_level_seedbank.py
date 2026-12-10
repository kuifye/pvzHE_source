"""Export mainline level seed-bank metadata from original level JSON."""
if __name__ == '__main__':
 raise SystemExit('批量关卡数据导出已停用，保护手工调整。')
import argparse,json,re
from pathlib import Path
from pvztool.formats.pck_tool import Pck

def parse_seedbank(data):
 """Parse legacy PacketBank and Feature/SeedBank, normalizing case first."""
 bank=data.get('PacketBank') or {}
 if bank:
  method=bank.get('Method','Unknown');values=bank.get('Value') or []
 else:
  feats={f.get('Name'): f.get('Data') or {} for f in data.get('Feature') or []}
  bank=feats.get('SeedBank') or {}
  method=bank.get('Method','Unknown');values=bank.get('Packet') or []
 method=method[:1].upper()+method[1:].lower() if isinstance(method,str) and method else 'Unknown'
 names=[]
 if method in ('Choose','Preset'):
  for value in values:
   name=value if isinstance(value,str) else value.get('PacketName','') if isinstance(value,dict) else ''
   if name:names.append(name)
 return method,names

def main():
 a=argparse.ArgumentParser();a.add_argument('--pck',required=True);a.add_argument('--output',type=Path,required=True);args=a.parse_args()
 pack=Pck(args.pck); rows=[]
 for entry in pack.entries:
  if not re.search(r'/Chapter\d+/Level\d+_\d+\.json$',entry['path']):continue
  data=json.loads(pack.read(entry));method,names=parse_seedbank(data)
  rows.append((data.get('Name',''),method,names))
 lines=['/* Generated from original mainline level JSON; do not edit. */']
 for i,(name,method,names) in enumerate(rows):
  if names: lines.append('static const char *const LEVEL_SEED_%d[] = {%s};' % (i,','.join(json.dumps(n) for n in names)))
 lines.append('static const LevelSeedBankMeta LEVEL_SEEDBANK_META[] = {')
 for i,(name,method,names) in enumerate(rows):
  lines.append('    {%s,%s,%s,%d},' % (json.dumps(name),json.dumps(method),('LEVEL_SEED_%d'%i if names else '0'),len(names)))
 lines.append('};');args.output.write_text('\n'.join(lines)+'\n',encoding='utf8');print('levels',len(rows))
if __name__=='__main__':main()
