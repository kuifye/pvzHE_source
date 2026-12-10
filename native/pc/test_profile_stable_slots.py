"""Stable profile slot ownership, V1 migration, and cross-record journal isolation.

Run with: python3 native/pc/test_profile_stable_slots.py
Uses a temporary PROFILE_ROOT and host C compiler; never reads real Vita saves.
"""
import ctypes
from pathlib import Path
import struct
import subprocess
import tempfile

REPO = Path(__file__).resolve().parents[2]
MAX = 8
NAME_SIZE = 24
LEGACY_MAGIC = 0x31524650
NEW_MAGIC = 0x32524650


class LegacyCatalog(ctypes.Structure):
    _fields_ = [
        ("magic", ctypes.c_uint32),
        ("generation", ctypes.c_uint32),
        ("count", ctypes.c_uint32),
        ("active", ctypes.c_uint32),
        ("names", (ctypes.c_char * NAME_SIZE) * MAX),
        ("checksum", ctypes.c_uint32),
    ]


def fnv(data):
    h = 2166136261
    for b in data:
        h = ((h ^ b) * 16777619) & 0xFFFFFFFF
    return h


def legacy_record(names, active, generation):
    record = LegacyCatalog()
    record.magic = LEGACY_MAGIC
    record.generation = generation
    record.count = len(names)
    record.active = active
    for i, name in enumerate(names):
        b = name.encode("ascii")
        assert len(b) < NAME_SIZE
        ctypes.memmove(
            ctypes.addressof(record) + LegacyCatalog.names.offset + i * NAME_SIZE,
            b + b"\0",
            len(b) + 1,
        )
    record.checksum = fnv(bytes(record)[: LegacyCatalog.checksum.offset])
    return bytes(record)


def bind(lib):
    for fn in ("profile_init", "profile_count", "profile_active", "profile_delete",
               "profile_create", "profile_select", "profile_rename"):
        getattr(lib, fn).restype = ctypes.c_int
    lib.profile_name.argtypes = [ctypes.c_int]
    lib.profile_name.restype = ctypes.c_char_p
    lib.profile_path.argtypes = [ctypes.c_int]
    lib.profile_path.restype = ctypes.c_char_p
    lib.profile_delete.argtypes = [ctypes.c_int]
    lib.profile_create.argtypes = [ctypes.c_char_p]
    lib.profile_select.argtypes = [ctypes.c_int]
    lib.profile_rename.argtypes = [ctypes.c_int, ctypes.c_char_p]
    return lib


with tempfile.TemporaryDirectory(prefix="pvzh_profile_slots_") as rootdir:
    root = Path(rootdir)
    target = root / "profile.so"
    subprocess.run(
        ["cc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-shared", "-fPIC",
         f'-DPROFILE_ROOT="{rootdir}"',
         str(REPO / "native/src/profile.c"), "-o", str(target)],
        check=True,
    )
    lib = bind(ctypes.CDLL(str(target)))

    # Existing current-format V1 catalog: rows and disk slots are positional.
    names = ["ONE", "TWO", "THREE"]
    (root / "profiles_v1_0.dat").write_bytes(legacy_record(names, 2, 8))
    (root / "profiles_v1_1.dat").write_bytes(legacy_record(names, 2, 9))
    for slot, name in enumerate(names, 1):
        (root / f"player{slot:02}_progress_v1.dat").write_bytes(name.encode())
        (root / f"player{slot:02}_cards_v1.dat.bak").write_bytes(
            (name + " cards backup").encode()
        )
        (root / f"player{slot:02}_purchase.txn").write_bytes(
            (name + " pending journal").encode()
        )
        for suffix in (".dat", ".dat.bak", ".tmp", ".dat.tmp", ".deleted", ".deleted.tmp"):
            (root / f"player{slot:02}_survival_ckpt{suffix}").write_bytes(
                (name + " checkpoint " + suffix).encode()
            )

    assert lib.profile_init() == 1
    assert lib.profile_count() == 3 and lib.profile_active() == 2
    assert Path(lib.profile_path(0).decode()).name == "player03_progress_v1.dat"

    # Deleting the middle player must not rename or overwrite player03 files.
    assert lib.profile_delete(1) == 1
    assert lib.profile_count() == 2
    assert lib.profile_name(1) == b"THREE"
    assert Path(lib.profile_path(0).decode()).name == "player03_progress_v1.dat"
    assert (root / "player03_progress_v1.dat").read_bytes() == b"THREE"
    assert (root / "player03_purchase.txn").read_bytes() == b"THREE pending journal"
    assert (root / "player03_cards_v1.dat.bak").read_bytes() == b"THREE cards backup"
    for suffix in (".dat", ".dat.bak", ".tmp", ".dat.tmp", ".deleted", ".deleted.tmp"):
        assert (root / f"player03_survival_ckpt{suffix}").read_bytes() == (
            "THREE checkpoint " + suffix
        ).encode()
        assert not (root / f"player02_survival_ckpt{suffix}").exists()
    assert not (root / "player02_progress_v1.dat").exists()
    assert not (root / "player02_purchase.txn").exists()

    # Deletion commits two V2 catalog copies before reclaiming physical slot 2.
    assert all(
        struct.unpack("<I", (root / f"profiles_v1_{i}.dat").read_bytes()[:4])[0]
        == NEW_MAGIC for i in (0, 1)
    )
    # An unknown orphan is not proof of a completed deletion. Never wipe
    # it during init/create: skip this slot and pick a different physical ID.
    orphan = root / "player02_survival_ckpt.dat.bak"
    orphan.write_bytes(b"RECOVERABLE UNKNOWN ORPHAN")
    assert lib.profile_create(b"FOUR") == 1
    assert Path(lib.profile_path(0).decode()).name == "player04_progress_v1.dat"
    assert orphan.read_bytes() == b"RECOVERABLE UNKNOWN ORPHAN"
    assert not (root / "player02_purchase.txn").exists()
    (root / "player04_progress_v1.dat").write_bytes(b"FOUR")

    # A subsequent deletion leaves both remaining physical identities intact.
    assert lib.profile_delete(0) == 1
    assert lib.profile_name(0) == b"THREE"
    assert lib.profile_name(1) == b"FOUR"
    assert (root / "player03_progress_v1.dat").read_bytes() == b"THREE"
    assert (root / "player04_progress_v1.dat").read_bytes() == b"FOUR"
    assert not (root / "player01_progress_v1.dat").exists()
    assert orphan.read_bytes() == b"RECOVERABLE UNKNOWN ORPHAN"
    for suffix in (".dat", ".dat.bak", ".tmp", ".dat.tmp", ".deleted", ".deleted.tmp"):
        assert not (root / f"player01_survival_ckpt{suffix}").exists()

    # Fallback to the older, checksummed catalog must preserve the same slots.
    catalogs = [(root / f"profiles_v1_{i}.dat") for i in (0, 1)]
    newest = max(catalogs, key=lambda p: struct.unpack_from("<I", p.read_bytes(), 4)[0])
    newest.write_bytes(b"damaged")
    assert lib.profile_init() == 1
    assert lib.profile_name(0) == b"THREE"
    assert lib.profile_name(1) == b"FOUR"
    assert (root / "player03_progress_v1.dat").read_bytes() == b"THREE"
    assert (root / "player04_progress_v1.dat").read_bytes() == b"FOUR"
    assert (root / "player03_survival_ckpt.dat.bak").read_bytes() == b"THREE checkpoint .dat.bak"
    # The writer's real .tmp name alone reserves an otherwise empty slot.
    actual_tmp=root / "player01_survival_ckpt.tmp"
    actual_tmp.write_bytes(b"INTERRUPTED CHECKPOINT")
    assert lib.profile_create(b"TEMP SAFE") == 1
    assert Path(lib.profile_path(0).decode()).name == "player05_progress_v1.dat"
    assert actual_tmp.read_bytes() == b"INTERRUPTED CHECKPOINT"
    print("PASS V1 migration, stable slots, journal+checkpoint+tombstone isolation, deletion and catalog fallback")
