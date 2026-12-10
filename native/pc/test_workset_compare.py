from pathlib import Path
import tempfile,importlib.util
R=Path(__file__).resolve().parents[2]
spec=importlib.util.spec_from_file_location('compare_worksets',R/'native/pc/compare_worksets.py');m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
def fixture(policy):
 return f'''# SYNTHETIC PARSER TEST, NOT PERFORMANCE DATA
WORKSET group=1 scene=10 level=- load=render-bench-F-run1 seed=0 policy={policy} budget_bytes=67108864 samples=3600 loads=100 evictions=50 misses=100 failures=0 p95_upper_us=17000 p99_upper_us=34000 interval_max_us=100000
WS_TOTAL group=1 repeats=20 repeat_load_us=100 pending_current_page_frames=20 missing_frames=10
WS_DIAGNOSTIC group=1 lookahead=0 top20_complete=1
WS_ENTITY group=1 type=ZombieNormal action=0 count=200
WS_CORRECTNESS group=1 plant_draws=0 zombie_draws=720000 plant_holds=0 zombie_holds=5 cold_fallbacks=1 visual_failures=0
'''
with tempfile.TemporaryDirectory() as t:
 d=Path(t);a=d/'lru.log';b=d/'dynamic.log';a.write_text(fixture('lru'));b.write_text(fixture('dynamic'))
 assert m.compare(a,b,'F')['metrics']['p99_upper_us']['dynamic']==34000
 a.write_text(fixture('lru')+fixture('lru').replace('group=1','group=2').replace('samples=3600','samples=10'))
 assert m.compare(a,b,'F')['samples']==3600
 a.write_text(fixture('lru'))
 for before,after in [('samples=3600','samples=3599'),('seed=0','seed=1'),('budget_bytes=67108864','budget_bytes=33554432'),('count=200','count=100'),('lookahead=0','lookahead=1'),('top20_complete=1','top20_complete=0')]:
  b.write_text(fixture('dynamic').replace(before,after))
  try:m.compare(a,b,'F')
  except ValueError:pass
  else:raise AssertionError('accepted mismatched '+before)
print('PASS A/B log comparison refuses incomplete captures, different seed/budget/census/lookahead and diagnostic overflow; synthetic parser fixtures only')
