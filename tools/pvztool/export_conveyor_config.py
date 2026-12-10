"""Export mainline conveyor configuration, priority queue and wave additions."""
if __name__ == '__main__':
 raise SystemExit('批量关卡数据导出已停用，保护手工调整。')
import argparse,json,re
from pathlib import Path
from pvztool.formats.pck_tool import Pck

def packet(v):
 if not isinstance(v,dict) or not isinstance(v.get('Name'),str):raise ValueError('invalid conveyor packet')
 if v.get('Override'):raise ValueError('unsupported packet override: '+v['Name'])
 return (v['Name'],int(v.get('Weight',0)),int(v.get('MinNum',-1)),float(v.get('MinMagnification',0)),int(v.get('MaxNum',-1)),float(v.get('MaxMagnification',0)))

def extract(d):
 bank=d.get('PacketBank') or {};features={x.get('Name'):x.get('Data') or {} for x in d.get('Feature') or []}
 seed=features.get('SeedBank') or {};method=bank.get('Method') or seed.get('Method','')
 if str(method).lower()!='conveyor':return None
 values=bank.get('Value') or [];data=features.get('ConveyorBelt')
 priority_extra=[]
 if not data:
  if len(values)==1 and isinstance(values[0],dict) and 'Packet' in values[0]:data=values[0]
  else:data=bank.get('ConveyorPreset') or {};priority_extra=values
 def name(x):
  if isinstance(x,str):return x
  if isinstance(x,dict) and isinstance(x.get('PacketName'),str) and len(x)==1:return x['PacketName']
  raise ValueError('unsupported priority packet override')
 pri=[name(x) for x in (data.get('PacketPrioritySpawnList') or [])+priority_extra]
 events=[]
 for wave,items in enumerate(data.get('WaveEvent') or []):
  for item in items or []:
   if item.get('EventName')!='AddPacket':raise ValueError('unsupported conveyor event')
   events.append((wave,packet(item.get('Value') or {})))
 return {'level':d['Name'],'type':data.get('Type','Default'),'interval':float(data.get('Interval',3)),
         'increase_every':int(data.get('IntervalIncreaseEvery',2)), 'magnification':float(data.get('IntervalMagnification',0.5)),
         'max_count':int(data.get('MaxPacketCount',14)), 'packets':[packet(x) for x in (data.get('Packet') or [])],
         'priority':pri,'events':events}

def main():
 p=argparse.ArgumentParser();p.add_argument('--pck',required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
 pack=Pck(a.pck);rows=[]
 for e in pack.entries:
  if re.search(r'/Chapter\d+/Level\d+_\d+\.json$',e['path']):
   r=extract(json.loads(pack.read(e)))
   if r:rows.append(r)
 if not rows:raise ValueError('no conveyor configs')
 def entry(v):
  n,w,mn,mm,mx,xm=v;return '{%s,%d,%d,%.17g,%d,%.17g}'%(json.dumps(n),w,mn,mm,mx,xm)
 lines=['/* Generated from original mainline conveyor data; do not edit. */']
 for i,r in enumerate(rows):
  if r['packets']:lines.append('static const RainPacketConfig CONVEYOR_PACKETS_%d[] = {%s};'%(i,','.join(entry(x) for x in r['packets'])))
  if r['priority']:lines.append('static const char *const CONVEYOR_PRIORITY_%d[] = {%s};'%(i,','.join(json.dumps(x) for x in r['priority'])))
  if r['events']:lines.append('static const ConveyorWaveEvent CONVEYOR_EVENTS_%d[] = {%s};'%(i,','.join('{%d,%s}'%(w,entry(e)) for w,e in r['events'])))
 lines.append('static const ConveyorLevelConfig CONVEYOR_LEVELS[] = {')
 for i,r in enumerate(rows):
  lines.append('    {%s,%s,%.17g,%d,%.17g,%d,%s,%d,%s,%d,%s,%d},'%(json.dumps(r['level']),json.dumps(r['type']),r['interval'],r['increase_every'],r['magnification'],r['max_count'],('CONVEYOR_PACKETS_%d'%i if r['packets'] else '0'),len(r['packets']),('CONVEYOR_PRIORITY_%d'%i if r['priority'] else '0'),len(r['priority']),('CONVEYOR_EVENTS_%d'%i if r['events'] else '0'),len(r['events'])))
 lines.append('};');a.output.write_text('\n'.join(lines)+'\n',encoding='utf8');print('conveyor levels',len(rows),'packet entries',sum(len(r['packets']) for r in rows),'wave additions',sum(len(r['events']) for r in rows))
if __name__=='__main__':main()
