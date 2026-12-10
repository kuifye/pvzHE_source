#!/usr/bin/env python3
"""Run the actual linked Thumb context-save/restore instructions, not a Vita simulation.

Usage: python native/pc/test_vita_jump_context.py --nm /sdk/bin/arm-vita-eabi-nm /build/pvzhyb
Requires Unicorn 2.x. Supply the unstripped ELF and matching SDK explicitly.
"""
import hashlib
import json
import pathlib
import struct
import subprocess
import argparse
import unicorn

from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_HOOK_MEM_WRITE
from unicorn import arm_const as arm

CODE, ARENA, STACK, LANDING = 0x10000, 0x20000, 0x30000, 0x11000
BUF = ARENA + 0x200


def read_routines(path, nm_path):
    raw = path.read_bytes()
    if raw[:7] != b"\x7fELF\x01\x01\x01" or struct.unpack_from("<H", raw, 18)[0] != 40:
        raise ValueError("Expected a little-endian ARM32 ELF")
    nm = subprocess.check_output([str(nm_path), "-S", "--defined-only", str(path)], text=True)
    routines = {}
    phoff = struct.unpack_from("<I", raw, 28)[0]
    entsz, count = struct.unpack_from("<HH", raw, 42)
    for line in nm.splitlines():
        fields = line.split()
        if len(fields) != 4 or fields[3] not in ("setjmp", "longjmp"):
            continue
        name, addr, size = fields[3], int(fields[0], 16) & ~1, int(fields[1], 16)
        for i in range(count):
            kind, off, va, _, filelen, _, flags, _ = struct.unpack_from("<8I", raw, phoff+i*entsz)
            if kind == 1 and flags & 1 and va <= addr and addr + size <= va + filelen:
                start = off + addr - va
                routines[name] = (addr, raw[start:start+size])
                break
    if routines.keys() != {"setjmp", "longjmp"}:
        raise ValueError("Missing linked context routines")
    return routines


def run(routines, capacity):
    uc = Uc(UC_ARCH_ARM, UC_MODE_THUMB)
    for base, size in ((CODE, 8192), (ARENA, 4096), (STACK, 4096)):
        uc.mem_map(base, size)
    save = routines["setjmp"][1]
    restore = routines["longjmp"][1]
    uc.mem_write(CODE, save)
    uc.mem_write(CODE + 0x100, restore)
    uc.mem_write(ARENA, b"\xa5" * 4096)
    uc.reg_write(arm.UC_ARM_REG_C1_C0_2, 0xf << 20)
    uc.reg_write(arm.UC_ARM_REG_FPEXC, 1 << 30)
    gprs = [getattr(arm, "UC_ARM_REG_R%d" % i) for i in range(4, 12)]
    dregs = [getattr(arm, "UC_ARM_REG_D%d" % i) for i in range(8, 16)]
    spreg, lrreg = arm.UC_ARM_REG_SP, arm.UC_ARM_REG_LR
    init = {r: 0x45000000 + i for i, r in enumerate(gprs)}
    init.update({r: 0x4123456789abcdef + i for i, r in enumerate(dregs)})
    init.update({spreg: STACK + 0x800, lrreg: LANDING | 1})
    for r, v in init.items():
        uc.reg_write(r, v)
    writes = []
    uc.hook_add(UC_HOOK_MEM_WRITE, lambda u, a, addr, size, val, data: writes.append((addr, size)))
    uc.reg_write(arm.UC_ARM_REG_R0, BUF)
    uc.emu_start(CODE | 1, LANDING, count=20)
    assert uc.reg_read(arm.UC_ARM_REG_PC) == LANDING
    assert uc.reg_read(arm.UC_ARM_REG_R0) == 0
    written = sorted({a for p, n in writes for a in range(p-BUF, p-BUF+n)})
    assert written == list(range(104)), written
    beyond = list(range(capacity, max(written)+1))
    assert bytes(uc.mem_read(BUF+capacity+len(beyond),32-len(beyond))) == b"\xa5"*(32-len(beyond))
    if beyond:
        assert bytes(uc.mem_read(BUF+capacity, len(beyond))) != b"\xa5"*len(beyond)
    assert bytes(uc.mem_read(BUF-32, 32)) == b"\xa5"*32
    for r, v in init.items():
        uc.reg_write(r, v ^ 0x12345678)
    uc.reg_write(arm.UC_ARM_REG_R0, BUF)
    uc.reg_write(arm.UC_ARM_REG_R1, 7)
    uc.emu_start((CODE+0x100)|1, LANDING, count=20)
    assert uc.reg_read(arm.UC_ARM_REG_PC) == LANDING and uc.reg_read(arm.UC_ARM_REG_R0) == 7
    assert all(uc.reg_read(r) == v for r, v in init.items() if r != lrreg)
    uc.reg_write(arm.UC_ARM_REG_R0, BUF)
    uc.reg_write(arm.UC_ARM_REG_R1, 0)
    uc.emu_start((CODE+0x100)|1, LANDING, count=20)
    assert uc.reg_read(arm.UC_ARM_REG_PC) == LANDING and uc.reg_read(arm.UC_ARM_REG_R0) == 1
    return {"buffer_bytes":capacity, "written_bytes":len(written), "first_overflow_offset":beyond[0] if beyond else None,
            "overflow_bytes":len(beyond), "nonzero_longjmp_return":7, "zero_longjmp_return":1,
            "gpr_r4_to_r11_sp_and_d8_to_d15_restored":True}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("elf", type=pathlib.Path)
    parser.add_argument("--nm", required=True, type=pathlib.Path)
    parser.add_argument("--report", type=pathlib.Path, help="optional new JSON output (never overwritten)")
    args = parser.parse_args()
    path = args.elf.resolve()
    routines = read_routines(path, args.nm)
    output = json.dumps({"elf":str(path), "elf_sha256":hashlib.sha256(path.read_bytes()).hexdigest(),
        "unicorn":unicorn.__version__,
        "routines":{k:{"address":hex(a),"bytes":len(b),"sha256":hashlib.sha256(b).hexdigest()} for k,(a,b) in routines.items()},
        "cases":[run(routines,n) for n in (92,160)], "scope":"CPU emulator only; not device boot or full PNG decode"}, indent=2)
    if args.report is not None:
        with args.report.open("x") as out:
            out.write(output + "\n")
    print(output)
