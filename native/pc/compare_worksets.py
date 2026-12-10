"""Compare two cold, fixed 3600-frame gallery runs; never infer device timings."""
from pathlib import Path
import argparse,json,re

def read_groups(path):
 groups={};current=None
 for line in Path(path).read_text(encoding='utf-8-sig',errors='replace').splitlines():
  tag=line.strip().split(' ',1)[0] if line.strip() else ''
  if tag not in {'WORKSET','WS_TOTAL','WS_DIAGNOSTIC','WS_ENTITY','WS_CORRECTNESS','WS_UNPROFILED','RENDER_PROFILE','RENDER_PHASE'}:continue
  row=dict(re.findall(r'(\w+)=([^\s]+)',line));gid=row.get('group')
  if not gid:continue
  if tag=='WORKSET':groups[gid]={'summary':row,'entities':[]}
  if gid not in groups:continue
  if tag=='WS_ENTITY':groups[gid]['entities'].append((row['type'],row['action'],int(row['count'])))
  elif tag=='RENDER_PHASE':groups[gid].setdefault(tag,{})[row['phase']]=row
  elif tag!='WORKSET':groups[gid][tag]=row
 return list(groups.values())

def select(path,policy,case):
 rows=[r for r in read_groups(path) if r['summary'].get('policy')==policy and re.fullmatch('render-bench-'+case+r'-run\d+',r['summary'].get('load',''))]
 if not rows:raise ValueError(f'{path}: no {policy} benchmark {case}')
 complete=[r for r in rows if int(r['summary']['samples'])==3600]
 if not complete:raise ValueError(f'{path}: expected completed fixed 3600-frame capture')
 r=complete[-1]
 if r.get('WS_DIAGNOSTIC',{}).get('top20_complete')!='1':raise ValueError(f'{path}: diagnostic capacity overflow or missing diagnostic row')
 return r

def compare(a,b,case):
 a=select(a,'lru',case);b=select(b,'dynamic',case)
 for key in ['scene','level','seed','budget_bytes','samples']:
  if a['summary'].get(key)!=b['summary'].get(key):raise ValueError('mismatched '+key)
 if sorted(a['entities'])!=sorted(b['entities']) or not a['entities']:raise ValueError('entity/state census differs or missing')
 if a['WS_DIAGNOSTIC']['lookahead']!=b['WS_DIAGNOSTIC']['lookahead']:raise ValueError('lookahead differs')
 result={'case':case,'budget_bytes':int(a['summary']['budget_bytes']),'samples':3600,'quantiles':'1 ms histogram upper bounds','asset_identity':'must use identical installed data; not provable from these logs','metrics':{}}
 for section,keys in [('summary',['loads','evictions','misses','failures','p95_upper_us','p99_upper_us','interval_max_us']),('WS_TOTAL',['repeats','repeat_load_us','pending_current_page_frames','missing_frames']),('WS_CORRECTNESS',['plant_draws','zombie_draws','plant_holds','zombie_holds','cold_fallbacks','visual_failures'])]:
  for key in keys:
   x=int(a.get(section,{})[key]);y=int(b.get(section,{})[key]);result['metrics'][key]={'lru':x,'dynamic':y,'difference':y-x}
 result['render_profile']={policy:{key:run.get(key,{}) for key in ['WS_UNPROFILED','RENDER_PROFILE','RENDER_PHASE']} for policy,run in [('lru',a),('dynamic',b)]}
 result['animation_note']='Counters do not prove layer/pose correctness. Review device visuals; reduced holds alone is not a pass.'
 return result

if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('lru_log');p.add_argument('dynamic_log');p.add_argument('--case',default='F',choices=list('ABCDEFG'));args=p.parse_args()
 try:print(json.dumps(compare(args.lru_log,args.dynamic_log,args.case),ensure_ascii=False,indent=2))
 except (ValueError,KeyError) as e:p.error(str(e))
