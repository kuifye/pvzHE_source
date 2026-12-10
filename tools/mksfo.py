#!/usr/bin/env python3
# Corrected SFO generator for PS Vita homebrew (matching VitaShell/PVZ2 structure)
# CRITICAL: string fields use fmt 0x0204, integer fields use fmt 0x0404.
import struct, sys, os, zipfile

FMT_STR = 0x0204   # UTF-8 string  (Vita standard)
FMT_INT = 0x0404   # 32-bit integer (Vita standard)

def _enc_str(val):
    return val.encode('utf-8') + b'\x00'

def _enc_int(val):
    return struct.pack('<I', val & 0xFFFFFFFF)

def build_sfo(fields):
    # fields: ordered list of (name, 's'|'i', value, maxlen)
    # First pass: compute layout
    keys = b''
    key_offsets = {}
    for name, typ, val, maxlen in fields:
        key_offsets[name] = len(keys)
        keys += name.encode('utf-8') + b'\x00'
    # values buffer
    vals = b''
    val_offsets = {}
    index = []
    for name, typ, val, maxlen in fields:
        if typ == 's':
            raw = _enc_str(val)
            dlen = len(raw)
            dmax = max(maxlen, dlen)
        else:
            raw = _enc_int(val)
            dlen = 4
            dmax = 4
        val_offsets[name] = len(vals)
        vals += raw
        fmt = FMT_STR if typ == 's' else FMT_INT
        index.append((key_offsets[name], fmt, dlen, dmax, val_offsets[name]))
    keyoff = 20 + len(index) * 16
    valoff = keyoff + len(keys)
    buf = struct.pack('<5I', 0x46535000, 0x101, keyoff, valoff, len(index))
    for ko, fmt, dlen, dmax, off in index:
        buf += struct.pack('<HHIII', ko, fmt, dlen, dmax, off)
    buf += keys
    buf += vals
    return buf

# Canonical field set matching VitaShell (working) structure.
def canonical_fields(title_id='PVZHYB010', title='PvZ Hybrid', app_ver='01.00'):
    return [
        ('APP_VER',          's', app_ver,        8),
        ('ATTRIBUTE',        'i', 0x8000,         4),
        ('ATTRIBUTE2',       'i', 12,             4),
        ('ATTRIBUTE_MINOR',  'i', 16,             4),
        ('BOOT_FILE',        'i', 0,              32),
        ('CATEGORY',         's', 'gd',           4),
        ('CONTENT_ID',       's', '',             48),
        ('EBOOT_APP_MEMSIZE','i', 0,              4),
        ('EBOOT_ATTRIBUTE',  'i', 0,              4),
        ('EBOOT_PHY_MEMSIZE','i', 0,              4),
        ('LAREA_TYPE',       'i', 0,              4),
        ('NP_COMMUNICATION_ID','i',0,             16),
        ('PARENTAL_LEVEL',   'i', 1,              4),
        ('PSP2_DISP_VER',    's', '00.000',       8),
        ('PSP2_SYSTEM_VER',  'i', 0,              4),
        ('STITLE',           's', title,          52),
        ('TITLE',            's', title,          128),
        ('TITLE_ID',         's', title_id,       12),
        ('VERSION',          's', '01.00',        8),
    ]

def build_vpk(out_path, eboot_path, icon_path, sfo_path=None, title_id='PVZHYB010', title='PvZ Hybrid', app_ver='01.00'):
    if sfo_path and os.path.exists(sfo_path):
        sfo = open(sfo_path, 'rb').read()
    else:
        sfo = build_sfo(canonical_fields(title_id, title, app_ver))
    eboot = open(eboot_path, 'rb').read()
    icon = open(icon_path, 'rb').read()
    with zipfile.ZipFile(out_path, 'w', zipfile.ZIP_DEFLATED) as z:
        z.writestr('sce_sys/param.sfo', sfo)
        z.writestr('sce_sys/icon0.png', icon)
        z.writestr('eboot.bin', eboot)

if __name__ == '__main__':
    # Usage: python3 mksfo_fixed.py [sfo_out] [vpk_out eboot icon]
    if len(sys.argv) == 2:
        sfo = build_sfo(canonical_fields())
        open(sys.argv[1], 'wb').write(sfo)
        print('wrote SFO', sys.argv[1], len(sfo), 'bytes')
    elif len(sys.argv) == 4:
        build_vpk(sys.argv[1], sys.argv[2], sys.argv[3])
        print('wrote VPK', sys.argv[1])
    else:
        sfo = build_sfo(canonical_fields())
        open('param.sfo', 'wb').write(sfo)
        print('wrote param.sfo', len(sfo), 'bytes')
