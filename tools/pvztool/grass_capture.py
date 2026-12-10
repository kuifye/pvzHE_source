"""Validate real-lawn benchmark captures without hiding incomplete stages or tails."""
from pathlib import Path
import argparse,csv,collections,heapq,json,math,re

def fields(line):return dict(re.findall(r'(\w+)=([^\s]+)',line))
def analyze(folder,platform='unknown',offscreen=False):
 folder=Path(folder);meta={};stages={};current=None
 for line in (folder/'summary.log').read_text().splitlines():
  d=fields(line)
  if line.startswith('BATTLE_PERF '):meta=d
  elif line.startswith('STAGE '):
   i=int(d['index'])
   if i in stages:raise ValueError('Repeated stage ID')
   stages[i]=d;current=i
  elif line.startswith(('GAMEPLAY_DIGEST ','SUMMARY','STAGE_END ')):
   i=int(d.get('stage',d.get('index',current)))
   if i not in stages:raise ValueError('Summary before stage')
   stages[i].update(d)
 counts=collections.Counter();logic=collections.Counter();last=collections.defaultdict(int);intervals=collections.defaultdict(list);transitions=collections.defaultdict(list);sequence_ok=True;nrows=0;total_logic=0;dying=0
 cache_phases=("cache_pressure_wait_us","cache_load_us","cache_read_us","texture_create_us")
 slow=collections.defaultdict(list)
 with (folder/'frames.csv').open(newline='') as f:
  for row in csv.DictReader(f):
   i=int(row['stage']);tick=int(row['tick']);nrows+=1
   if tick==0:
    sequence_ok &= counts[i]==0
    transitions[i].append({key:int(row.get(key) or 0) for key in ["interval_us","update_us","prepare_us","draw_us","retire_wait_us","swap_us","previous_flush_us"]})
   else:
    sequence_ok &= tick==last[i]+1
    logic[i]+=1;total_logic+=1
   sequence_ok &= int(row['total_tick'])==total_logic
   last[i]=tick;counts[i]+=1
   t=int(row['interval_us'])
   if t>0:intervals[i].append(t)
   if t>0 and all(key in row for key in cache_phases):
    phases={key:int(row[key]) for key in (*cache_phases,"prepare_us","draw_us","retire_wait_us")}
    entry=(t,nrows,tick,phases)
    if len(slow[i])<5:heapq.heappush(slow[i],entry)
    else:heapq.heappushpop(slow[i],entry)
   dying=max(dying,int(row.get('dying_zombies',0)))
 errors=[];expected=int(meta.get('groups',0));seed=meta.get('seed')
 complete=bool(expected and seed and len(stages)==expected and set(stages)==set(range(expected)) and sequence_ok)
 for i,s in stages.items():
  if s.get('ticks')!=s.get('max_ticks') or s.get('reason')!='tick_limit' or logic[i]!=int(s.get('max_ticks',-1)):complete=False
  m=re.search(r'grass-real-(\d+)-',s.get('label',''));s['fixture']=int(m.group(1)) if m else None
  values=sorted(intervals[i])
  s['csv_interval_us']={k:(values[min(len(values)-1,math.ceil(q*len(values))-1)] if values else None) for k,q in [('p95',.95),('p99',.99),('max',1)]}
  s['csv_samples']=counts[i];s['logic_ticks']=logic[i];s['transition_phases_us']=transitions[i]
  if slow[i]:
   s['slow_frames']=[dict(interval_us=t,tick=tick,**phases)
                     for t,_,tick,phases in sorted(slow[i],reverse=True)]
  for key in ['probe_failures','read_failures','decode_gpu_failures','oversized','visual_failures','spawn_drops','io_error']:
   if key not in s or int(s[key])!=0:errors.append(dict(stage=i,metric=key,value=s.get(key)))
 grouped=collections.defaultdict(list)
 for s in stages.values():grouped[s['fixture']].append(s.get('value'))
 consistent=bool(complete and None not in grouped and all(len(v)==4 and None not in v and len(set(v))==1 for v in grouped.values()))
 return dict(platform=platform,offscreen=offscreen,revision=meta.get('revision'),seed=seed,expected_groups=expected,
  complete=complete,gameplay_consistent=consistent,runtime_failure_counters_zero=not errors,errors=errors,
  accepted=complete and consistent and not errors,csv_samples=nrows,logic_ticks=sum(logic.values()),transition_samples=nrows-sum(logic.values()),max_simultaneous_dying=dying,
  note='PC/offscreen timings are not PSV/GXM/audio evidence. CSV total_tick counts logic ticks; tick=0 stage-transition rows are retained. Their unavailable zero intervals are excluded from quantiles and their CPU phases are reported separately. Absent probes, missing frames and pose replays remain in stage metrics; deterministic acceptance does not imply smooth animation.',
  stages=[stages[i] for i in sorted(stages)])

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--capture',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--platform',choices=['PC','PSV','unknown'],default='unknown');p.add_argument('--offscreen',action='store_true');p.add_argument('--require-complete',action='store_true');a=p.parse_args()
 r=analyze(a.capture,a.platform,a.offscreen);a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(r,ensure_ascii=False,indent=2)+'\n');print(json.dumps({k:v for k,v in r.items() if k!='stages'},ensure_ascii=False,indent=2))
 if a.require_complete and not r['accepted']:raise SystemExit(1)
if __name__=='__main__':main()
