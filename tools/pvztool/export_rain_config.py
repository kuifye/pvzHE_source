"""Export original mainline RainPreset fields without discarding pool entries."""
if __name__ == '__main__':
 raise SystemExit('批量关卡数据导出已停用，保护手工调整。')
import argparse,json,re
from pathlib import Path
from pvztool.formats.pck_tool import Pck

def extract(data):
 bank=data.get('PacketBank') or {}
 if str(bank.get('Method','')).lower()!='rain': return None
 rain=bank.get('RainPreset') or {}
 entries=[]
 for x in rain.get('Packet') or []:
  if not isinstance(x,dict) or not isinstance(x.get('Name'),str): raise ValueError('invalid rain entry')
  if x.get('Override'): raise ValueError('unsupported rain packet override: '+x['Name'])
  entries.append((x['Name'],int(x.get('Weight',0)),int(x.get('MinNum',-1)),float(x.get('MinMagnification',0)),int(x.get('MaxNum',-1)),float(x.get('MaxMagnification',0))))
 return (data['Name'],str(rain.get('Type','Default')),float(rain.get('AliveTime',15)),float(rain.get('Interval',3)),entries)

def main():
 p=argparse.ArgumentParser();p.add_argument('--pck',required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();pack=Pck(a.pck);rows=[]
 for e in pack.entries:
  if re.search(r'/Chapter\d+/Level\d+_\d+\.json$',e['path']):
   row=extract(json.loads(pack.read(e)))
   if row:rows.append(row)
 if not rows:raise ValueError('no rain presets')
 lines=['/* Generated from original mainline RainPreset JSON; do not edit. */']
 for i,(name,kind,life,interval,entries) in enumerate(rows):
  lines.append('static const RainPacketConfig RAIN_PACKETS_%d[] = {'%i)
  for n,w,mn,mm,mx,xm in entries:
   lines.append('    {%s,%d,%d,%.17g,%d,%.17g},'%(json.dumps(n),w,mn,mm,mx,xm))
  lines.append('};')
 lines.append('static const RainLevelConfig RAIN_LEVELS[] = {')
 for i,(name,kind,life,interval,entries) in enumerate(rows):
  lines.append('    {%s,%s,%.8ff,%.8ff,RAIN_PACKETS_%d,%d},'%(json.dumps(name),json.dumps(kind),life,interval,i,len(entries)))
 lines.append('};');a.output.write_text('\n'.join(lines)+'\n',encoding='utf8');print('rain levels',len(rows),'entries',sum(len(r[4]) for r in rows))
if __name__=='__main__':main()
