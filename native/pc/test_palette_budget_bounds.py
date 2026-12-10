from pathlib import Path
import tempfile,subprocess
R=Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory() as name:
 d=Path(name);(d/'vita2d.h').write_text('typedef struct vita2d_texture vita2d_texture;')
 (d/'test.c').write_text(r'''
#include <assert.h>
#include <stdio.h>
#include "indexed_png.h"
int main(void){for(unsigned w=1;w<=4096;w++)for(unsigned h=1;h<=4096;h++){
 unsigned long long rgba=(((((unsigned long long)w+7)&~7ULL)*h*4+262143)&~262143ULL);
 unsigned long long reserve=sprite_png_gpu_bytes(w,h,3),resident=sprite_png_resident_model(w,h,3);
 assert(resident<=reserve&&reserve<=rgba);
 assert(sprite_png_gpu_bytes(w,h,2)==rgba&&sprite_png_resident_model(w,h,2)==rgba);
 }puts("PASS full 1..4096 geometry domain: compact resident <= conservative reservation <= original RGBA allocation, including failed palette migration");}
''')
 subprocess.run(['gcc','-std=c11','-O2','-Wall','-Wextra','-Werror','-DPVZ_VITA_BUILD=1','-DPVZ_COMPACT_PALETTE=1','-I'+str(d),'-I'+str(R/'native/src/rendering'),str(d/'test.c'),'-o',str(d/'test')],check=True)
 subprocess.run([str(d/'test')],check=True)
