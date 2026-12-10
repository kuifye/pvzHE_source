"""Export starting unlocks and mainline packet rewards from original PCK."""
if __name__ == '__main__':
 raise SystemExit('批量植物解锁数据导出已停用，保护手工调整。')
import argparse,json,re
from pathlib import Path
from pvztool.formats.pck_tool import Pck

def main():
 p=argparse.ArgumentParser();p.add_argument('--pck',required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
 pack=Pck(a.pck); starts=[];rewards=[]
 for e in pack.entries:
  if e['path'].endswith('/Save/TowerDefensePacketInit.json'):
   d=json.loads(pack.read(e));starts=sorted(k for k,v in d.items() if k.startswith('Plant') and v is True)
  if re.search(r'/Chapter\d+/Level\d+_\d+\.json$',e['path']):
   d=json.loads(pack.read(e));r=d.get('Reward') or {}
   if r.get('RewardType')=='Packet' and isinstance(r.get('RewardFirst'),str):rewards.append((d['Name'],r['RewardFirst']))
 if not starts or not rewards:raise ValueError('missing original starting unlocks or rewards')
 lines=['/* Generated from original TowerDefensePacketInit.json and mainline rewards. */', 'typedef struct { const char *level, *plant; } PlantUnlockReward;', 'static const char *const PLANT_UNLOCK_INITIAL[] = {']
 lines.extend('    %s,'%json.dumps(n) for n in starts);lines+=['};','static const PlantUnlockReward PLANT_UNLOCK_REWARDS[] = {']
 lines.extend('    {%s, %s},'%(json.dumps(l),json.dumps(n)) for l,n in sorted(rewards));lines+=['};']
 a.output.write_text('\n'.join(lines)+'\n',encoding='utf8');print('initial',len(starts),'mainline rewards',len(rewards))
if __name__=='__main__':main()
