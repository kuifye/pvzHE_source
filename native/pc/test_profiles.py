"""Exercise current profiles, old-file exclusion and recovery sidecar isolation using isolated temporary files."""
import ctypes
import pathlib
import subprocess
import tempfile

source = pathlib.Path(__file__).resolve().parents[1] / 'src' / 'profile.c'
with tempfile.TemporaryDirectory(prefix='pvzh_profile_test_') as tmp:
    root = pathlib.Path(tmp)
    libpath = root / 'profile.so'
    subprocess.run(['cc', '-std=c11', '-Wall', '-Wextra', '-Werror', '-shared', '-fPIC',
                    '-DPROFILE_ROOT="' + tmp + '"', str(source), '-o', str(libpath)], check=True)
    lib = ctypes.CDLL(str(libpath))
    lib.profile_path.argtypes = [ctypes.c_int]; lib.profile_path.restype = ctypes.c_char_p
    lib.profile_name.argtypes = [ctypes.c_int]; lib.profile_name.restype = ctypes.c_char_p
    lib.profile_create.argtypes = [ctypes.c_char_p]; lib.profile_rename.argtypes = [ctypes.c_int, ctypes.c_char_p]
    legacy = {'progress.dat': b'progress original', 'card_groups.dat': b'cards original', 'zen.dat': b'garden original'}
    for name, data in legacy.items(): (root / name).write_bytes(data)
    # Historical profile catalogs and per-player files must also remain ignored.
    for name in ['profiles0.dat','profiles1.dat','player01_progress.dat']:(root/name).write_bytes(b'old format')
    assert lib.profile_init() == 1 and lib.profile_count() == 1
    for i in range(5):assert not pathlib.Path(lib.profile_path(i).decode()).exists()
    pathlib.Path(lib.profile_path(0).decode()).write_bytes(b'current first player')
    assert lib.profile_is_admin() == 0
    assert lib.profile_create(b'ALICE') == 1 and lib.profile_active() == 1
    assert lib.profile_is_admin() == 0
    assert lib.profile_rename(1, b'Lizi_admin') == 1 and lib.profile_is_admin() == 1
    assert lib.profile_rename(1, b'ALICE') == 1 and lib.profile_is_admin() == 0
    for i in range(3): assert not pathlib.Path(lib.profile_path(i).decode()).exists()
    pathlib.Path(lib.profile_path(0).decode()).write_bytes(b'alice progress')
    assert lib.profile_select(0) == 1
    assert pathlib.Path(lib.profile_path(0).decode()).read_bytes() == b'current first player'
    assert lib.profile_rename(0, b'ALICE') == 0
    assert lib.profile_rename(0, b'BOB') == 1
    assert lib.profile_init() == 1 and lib.profile_name(0) == b'BOB'
    assert lib.profile_select(1) == 1 and pathlib.Path(lib.profile_path(0).decode()).read_bytes() == b'alice progress'
    assert all((root / n).read_bytes() == d for n, d in legacy.items())
    # Backup files must move with their owner when deleting another player.
    second = pathlib.Path(lib.profile_path(0).decode())
    pathlib.Path(str(second)+'.bak').write_bytes(b'alice backup')
    assert lib.profile_delete(0)==1
    assert pathlib.Path(lib.profile_path(0).decode()).read_bytes()==b'alice progress'
    assert pathlib.Path(lib.profile_path(0).decode()+'.bak').read_bytes()==b'alice backup'
    assert all((root/n).read_bytes()==b'old format' for n in ['profiles0.dat','profiles1.dat','player01_progress.dat'])
    # Damage the newest catalog; the previous verified catalog remains readable.
    slots = sorted(root.glob('profiles_v1_?.dat'), key=lambda p: p.stat().st_mtime_ns)
    slots[-1].write_bytes(b'partial write')
    assert lib.profile_init() == 1
    assert lib.profile_name(0)==b'ALICE'
    assert pathlib.Path(lib.profile_path(0).decode()).read_bytes()==b'alice progress'
    print('current profiles, no legacy import, isolation, sidecar relocation and catalog recovery: OK')
