"""Check per-player defeated-zombie persistence using isolated profiles."""
import ctypes,pathlib,subprocess,tempfile
src=pathlib.Path(__file__).resolve().parents[1]/'src'
with tempfile.TemporaryDirectory(prefix='pvzh_almanac_test_') as tmp:
 libpath=pathlib.Path(tmp)/'test.so'
 perf_stub=libpath.with_suffix('.c')
 perf_stub.write_text('#include "battle_perf.h"\nint audit_perf_active;\nint battle_perf_active(void){return audit_perf_active;}\n',encoding='utf-8')
 subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror','-shared','-fPIC','-DPROFILE_ROOT="'+tmp+'"',str(src/'profile.c'),str(src/'almanac_progress.c'),'-I'+str(src/'battle'),str(perf_stub),'-o',str(libpath)],check=True)
 lib=ctypes.CDLL(str(libpath));lib.profile_path.argtypes=[ctypes.c_int];lib.profile_path.restype=ctypes.c_char_p;lib.profile_create.argtypes=[ctypes.c_char_p];lib.almanac_record_defeat.argtypes=[ctypes.c_char_p];lib.almanac_zombie_defeated.argtypes=[ctypes.c_char_p]
 assert lib.profile_init();lib.almanac_progress_load();assert not lib.almanac_zombie_defeated(b'ZombieNormal')
 mode=ctypes.c_int.in_dll(lib,'audit_perf_active')
 mode.value=1;lib.almanac_record_defeat(b'ZombieNormal');assert not lib.almanac_zombie_defeated(b'ZombieNormal')
 mode.value=0
 lib.almanac_record_defeat(b'ZombieNormal');lib.almanac_record_defeat(b'ZombieNormal');assert lib.almanac_zombie_defeated(b'ZombieNormal')
 assert lib.profile_create(b'PLAYER2');lib.almanac_progress_load();assert not lib.almanac_zombie_defeated(b'ZombieNormal')
 lib.almanac_record_defeat(b'ZombieBoss');assert lib.profile_select(0);lib.almanac_progress_load();assert lib.almanac_zombie_defeated(b'ZombieNormal') and not lib.almanac_zombie_defeated(b'ZombieBoss')
 lib.almanac_zombie_seen.argtypes=[ctypes.c_char_p]
 lib.almanac_note_zombie_visible.argtypes=[ctypes.c_int,ctypes.c_char_p]
 assert lib.almanac_zombie_seen(b'ZombieNormal')
 mode.value=1
 lib.almanac_note_zombie_visible(10,b'ZombieImp')
 assert not lib.almanac_zombie_seen(b'ZombieImp')
 mode.value=0
 lib.almanac_note_zombie_visible(10,b'ZombieImp')
 lib.almanac_note_zombie_visible(10,b'ZombieImp')
 assert lib.almanac_zombie_seen(b'ZombieImp') and not lib.almanac_zombie_defeated(b'ZombieImp')
 lib.almanac_flush_seen()
 assert pathlib.Path(lib.profile_path(3).decode()).read_bytes()==b'ZombieNormal\n+ZombieImp\n'
 assert lib.profile_select(1);lib.almanac_progress_load()
 assert not lib.almanac_zombie_seen(b'ZombieImp') and lib.almanac_zombie_seen(b'ZombieBoss')
 assert lib.profile_select(0);lib.almanac_progress_load()
 assert lib.almanac_zombie_seen(b'ZombieImp') and not lib.almanac_zombie_defeated(b'ZombieImp')
 print('almanac profile isolation and persistence: OK')
