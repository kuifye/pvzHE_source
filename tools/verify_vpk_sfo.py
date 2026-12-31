#!/usr/bin/env python3
"""Extract param.sfo from a Vita VPK (which is a ZIP container) and verify
TITLE_ID / TITLE against the values required to avoid 0xF0030000."""
import struct, sys, os, zipfile

PSF_MAGIC = 0x46535000  # u32 magic as written by VitaShell/mksfo.py (LE bytes 00 50 53 46)

def parse_sfo(data: bytes, off: int):
    magic, ver, keyofs, valofs, count = struct.unpack_from('<IIIII', data, off)
    assert magic == PSF_MAGIC, f"bad SFO magic {magic:#x}"
    entries = []
    for i in range(count):
        base = off + 20 + i * 16
        nameofs, al, ty, valsize, totalsize, dataofs = struct.unpack_from('<HBBIII', data, base)
        name = data[off + keyofs + nameofs:].split(b'\x00', 1)[0].decode('utf-8', 'replace')
        val = data[off + valofs + dataofs: off + valofs + dataofs + valsize]
        if ty in (0x204, 2, 0x802):  # UTF-8 / UTF-8 special string
            val = val.split(b'\x00', 1)[0].decode('utf-8', 'replace')
        elif ty in (0x404, 0x40C, 4):  # int32 / int64
            val = int.from_bytes(val[:8], 'little')
        entries.append((name, ty, val))
    return entries

def main(path):
    with zipfile.ZipFile(path) as z:
        names = z.namelist()
        sfo_name = next((n for n in names if n.endswith('param.sfo')), None)
        if not sfo_name:
            print(f"[FAIL] no param.sfo entry in {path}; entries={names}")
            return 1
        raw = z.read(sfo_name)
    off = raw.find(struct.pack('<I', PSF_MAGIC))
    if off < 0:
        print(f"[FAIL] SFO magic not found inside {sfo_name}")
        return 1
    entries = parse_sfo(raw, off)
    print(f"=== SFO from {os.path.basename(path)} :: {sfo_name} ===")
    title_id = title = None
    for name, ty, val in entries:
        print(f"  {name:18s} = {val!r}")
        if name == 'TITLE_ID': title_id = val
        if name == 'TITLE': title = val
    print("--- verification ---")
    ok = True
    tid = title_id.decode('utf-8', 'replace').strip('\x00') if isinstance(title_id, bytes) else str(title_id)
    if tid != 'PVZHYB010':
        ok = False
        print(f"[FAIL] TITLE_ID = {tid!r} (need 'PVZHYB010', 9 chars) -> 0xF0030000 risk!")
    else:
        print("[OK] TITLE_ID = PVZHYB010 (9 chars) -> 0xF0030000 cleared")
    if title is not None:
        ttl = title.decode('utf-8', 'replace').strip('\x00') if isinstance(title, bytes) else str(title)
        print(f"[info] TITLE = {ttl!r}")
    print("RESULT:", "PASS" if ok else "FAIL")
    return 0 if ok else 1

if __name__ == '__main__':
    sys.exit(main(sys.argv[1]))
