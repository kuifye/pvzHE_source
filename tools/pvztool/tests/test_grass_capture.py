from pathlib import Path
import tempfile,unittest,csv
from pvztool.grass_capture import analyze
class GrassCapture(unittest.TestCase):
 def make(self,root,partial=False,mismatch=False,transitions=False):
  lines=['BATTLE_PERF groups=4 seed=1 revision=synthetic fixed_step_hz=60'];rows=[]
  for i in range(4):
   n=1 if partial and i==3 else 2
   lines += [f'STAGE index={i} label=grass-real-0-synthetic max_ticks=2',f'GAMEPLAY_DIGEST stage={i} value={"bad" if mismatch and i==2 else "same"}',f'SUMMARY stage={i} probe_failures=0 read_failures=0 decode_gpu_failures=0 oversized=0 visual_failures=0 spawn_drops=0 io_error=0',f'STAGE_END index={i} ticks={n} reason={"user_cancel" if n<2 else "tick_limit"}']
   if transitions and i>0:rows.append([i,0,sum(r[1]>0 for r in rows),200,1])
   for j in range(n):rows.append([i,j+1,sum(r[1]>0 for r in rows)+1,100+j,1])
  (root/'summary.log').write_text('\n'.join(lines))
  with (root/'frames.csv').open('w',newline='') as f:
   w=csv.writer(f);w.writerow(['stage','tick','total_tick','interval_us','dying_zombies']);w.writerows(rows)
 def test_complete_and_reject_truncation_mismatch_and_csv_loss(self):
  with tempfile.TemporaryDirectory() as d:
   root=Path(d);self.make(root);r=analyze(root,'PC',True);self.assertTrue(r['accepted']);self.assertEqual(r['logic_ticks'],8)
   self.make(root,transitions=True);r=analyze(root);self.assertTrue(r['accepted']);self.assertEqual(r['logic_ticks'],8);self.assertEqual(r['transition_samples'],3)
   self.make(root,partial=True);self.assertFalse(analyze(root)['accepted'])
   self.make(root,mismatch=True);self.assertFalse(analyze(root)['accepted'])
   self.make(root);p=root/'frames.csv';p.write_text('\n'.join(p.read_text().splitlines()[:-1]));self.assertFalse(analyze(root)['accepted'])
if __name__=='__main__':unittest.main()
