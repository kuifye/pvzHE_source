from pathlib import Path
import subprocess,tempfile
R=Path(__file__).resolve().parents[2]
incs=['-I'+str(R/'native/pc/perf/platform/include'),'-I'+str(R/'native/src'),'-I'+str(R/'native/generated/animate')]+['-I'+str(R/'native/src'/s) for s in ['animation','rendering','gameplay']]
with tempfile.TemporaryDirectory() as td:
 out=Path(td)/'plants'
 subprocess.run(['gcc','-std=gnu11','-O1','-g','-fsanitize=address,undefined','-fno-omit-frame-pointer','-ffunction-sections','-fdata-sections',*incs,str(R/'native/pc/plant_continuity_test.c'),str(R/'native/src/animation/plant_visual_action.c'),str(R/'native/src/animation/animation_clip.c'),'-Wl,--gc-sections','-lm','-o',str(out)],check=True)
 subprocess.run([str(out)],check=True)
