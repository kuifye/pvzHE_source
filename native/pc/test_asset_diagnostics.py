from pathlib import Path
import ast,subprocess,tempfile
R=Path(__file__).resolve().parents[2];PC=R.parent/'pvzpsv-pc'
module=ast.parse((R/'native/pc/test_asset_path.py').read_text(encoding='utf-8-sig'))
stub=next(ast.literal_eval(n.value) for n in module.body if isinstance(n,ast.Assign) and any(isinstance(t,ast.Name) and t.id=='stub' for t in n.targets))
stub=stub.replace('strncpy(last,p,511);kind=1;return (vita2d_texture*)1;','strncpy(last,p,511);kind=1;return strstr(p,"zombie_thumbs")?NULL:(vita2d_texture*)1;')
with tempfile.TemporaryDirectory() as td:
 d=Path(td);log=d/'asset-load.log';(d/'stub.c').write_text(stub)
 (d/'test.c').write_text('''#include <assert.h>
#include <sys/stat.h>
#include "asset_path.h"
#include "asset_diagnostics.h"
void configure(int,int);
static long size(void){struct stat s;assert(!stat(PVZ_ASSET_DIAG_LOG_PATH,&s));return s.st_size;}
int main(void){configure(1,0);asset_diag_init();long before=size();asset_diag_almanac(1);asset_diag_focus(2,17);
 const char*paths[]={"index_user.png","zombies_user.png","ground.png","zombie_card.png","zombie_window.png","zombie_thumbs.png"};
 for(int i=0;i<6;i++){char p[192];snprintf(p,sizeof(p),"app0:assets/game/almanac/%s",paths[i]);vita2d_texture*t=asset_load_png(p);assert((t!=NULL)==(i!=5));}
 asset_load_png("app0:assets/game/menu/other.png");
 for(int i=0;i<70;i++)asset_diag_animation_request("zombies/ZombieNormal/Walk__part000.png",4);
 unsigned long long start=asset_diag_prepare_begin();asset_diag_prepare_end(start,2,3);
 assert(size()==before); /* UI/request sampling itself never writes a log */
 asset_diag_almanac(0);assert(size()>before);asset_diag_shutdown();return 0;}
'''.replace('#include <assert.h>','#include <assert.h>\n#include <stdio.h>'))
 incs=['-I'+str(PC/'include'),'-I'+str(R/'native/src/rendering'),'-I'+str(R/'native/src/animation')]
 subprocess.run(['gcc','-std=gnu11','-O1','-DPVZ_ASSET_LOAD_DIAGNOSTICS=1','-DPVZ_ASSET_DIAG_LOG_PATH="'+str(log)+'"',*incs,str(d/'test.c'),str(d/'stub.c'),str(R/'native/src/rendering/asset_path.c'),str(R/'native/src/rendering/asset_diagnostics.c'),str(R/'native/src/animation/animation_data_path.c'),'-o',str(d/'test')],check=True)
 subprocess.run([str(d/'test')],check=True);text=log.read_text();assert 'HOST_TEST_NOT_DEVICE' in text and text.count('UI_SYNC ')==6 and 'status=FAILED' in text and 'DIAG_DROPPED' in text and 'ANIM_REQUEST' in text and 'ANIM_PREPARE' in text
 for token in ['read_us=','decode_gpu_us=','total_us=','before_user=','after_cdram=','before_phycont=']:assert token in text
 out=R/'work/almanac-diag-host-example.log';out.write_text(text)
 print('PASS staged resource labels/status, bounded diagnostic queue, no per-event log I/O, UI/animation separation and explicit host-only log labeling')
 print('FORMAT EXAMPLE ONLY (mock texture factory; NOT PSV timing):',out)
