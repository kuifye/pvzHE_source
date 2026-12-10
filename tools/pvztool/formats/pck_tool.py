#!/usr/bin/env python3
"""Godot 4 PCK (GDPC) 目录解析器 / 提取器（支持 pack_version 1-4）。

用法:
  python pck_tool.py list  <game.pck> [--json out.json]
  python pck_tool.py extract <game.pck> <outdir> [--filter substr]
  python pck_tool.py cat <game.pck> <path> [outfile]

pack_version 4（Godot 4.5+）目录表放在包尾，头里给 dir_offset；
只读目录表，不加载整包。
"""
import struct, sys, json, os

PACK_HEADER_MAGIC = 0x43504447  # "GDPC"
PACK_DIR_ENCRYPTED = 1 << 0
PACK_REL_FILEBASE = 1 << 1


class Pck:
    def __init__(self, path):
        self.path = path
        self.f = open(path, 'rb')
        self.filesize = os.path.getsize(path)
        magic, self.pack_version, vmaj, vmin, vpatch, flags = struct.unpack('<IIIIII', self.f.read(24))
        if magic != PACK_HEADER_MAGIC:
            raise ValueError('not a Godot pck: magic=%#x' % magic)
        self.godot_ver = (vmaj, vmin, vpatch)
        self.flags = flags
        self.file_base = struct.unpack('<Q', self.f.read(8))[0]
        self.dir_offset = 0
        if self.pack_version >= 4:
            self.dir_offset = struct.unpack('<Q', self.f.read(8))[0]
        self.f.read(16 * 4)  # reserved
        self.entries = []
        if self.pack_version >= 4:
            self.f.seek(self.dir_offset)
            self.file_count = struct.unpack('<I', self.f.read(4))[0]
        else:
            self.file_count = struct.unpack('<I', self.f.read(4))[0]
        self._parse_dir()

    def _parse_dir(self):
        f = self.f
        for _ in range(self.file_count):
            (plen,) = struct.unpack('<I', f.read(4))
            p = f.read(plen).split(b'\x00', 1)[0].decode('utf-8', 'replace')
            off, size = struct.unpack('<QQ', f.read(16))
            md5 = f.read(16)
            # Godot 4.4+ / pack_version 4 每条目追加 u32 flags（实测布局:
            # plen|path|offset u64|size u64|md5[16]|flags u32）
            fl = 0
            if self.pack_version >= 4 or self.godot_ver >= (4, 4, 0):
                raw = f.read(4)
                if len(raw) == 4:
                    fl = struct.unpack('<I', raw)[0]
            self.entries.append({'path': p, 'offset': off, 'size': size,
                                 'md5': md5.hex(), 'flags': fl})

    def read(self, e):
        # PACK_REL_FILEBASE: 条目 offset 相对 file_base
        pos = e['offset'] + (self.file_base if (self.flags & PACK_REL_FILEBASE) else 0)
        self.f.seek(pos)
        # Windows SMB servers may reject a single large read (e.g. an 80 MiB
        # atlas) even though the same file is readable in smaller chunks.
        remaining = e['size']
        chunks = []
        while remaining:
            data = self.f.read(min(remaining, 4 * 1024 * 1024))
            if not data:
                raise EOFError('truncated PCK entry: %s' % e.get('path', '<unknown>'))
            chunks.append(data)
            remaining -= len(data)
        return b''.join(chunks)

    def find(self, want):
        for x in self.entries:
            if x['path'] == want or x['path'] == 'res://' + want:
                return x
        return None

    def close(self):
        self.f.close()


def main():
    if len(sys.argv) < 3:
        print(__doc__)
        return 1
    cmd, pck_path = sys.argv[1], sys.argv[2]
    p = Pck(pck_path)
    total = sum(e['size'] for e in p.entries)
    print('# pck=%s godot=%s pack_version=%d flags=%#x file_base=%#x dir_offset=%#x files=%d payload=%.1fMB'
          % (pck_path, '.'.join(map(str, p.godot_ver)), p.pack_version, p.flags,
             p.file_base, p.dir_offset, len(p.entries), total / 1048576))

    if cmd == 'list':
        if '--json' in sys.argv:
            out = sys.argv[sys.argv.index('--json') + 1]
            rows = [{'path': e['path'], 'size': e['size'], 'offset': e['offset'],
                     'md5': e['md5'], 'flags': e['flags']} for e in p.entries]
            json.dump(rows, open(out, 'w', encoding='utf-8'), ensure_ascii=False)
            print('# wrote', out)
        else:
            for e in p.entries:
                print('%10d  %s' % (e['size'], e['path']))
    elif cmd == 'extract':
        outdir = sys.argv[3]
        flt = sys.argv[sys.argv.index('--filter') + 1] if '--filter' in sys.argv else ''
        n = 0
        for e in p.entries:
            if flt and flt not in e['path']:
                continue
            rel = e['path'].replace('res://', '').lstrip('/')
            dst = os.path.join(outdir, rel)
            d = os.path.dirname(dst)
            if d:
                os.makedirs(d, exist_ok=True)
            with open(dst, 'wb') as w:
                w.write(p.read(e))
            n += 1
        print('# extracted', n, 'files ->', outdir)
    elif cmd == 'cat':
        e = p.find(sys.argv[3])
        if not e:
            print('not found:', sys.argv[3])
            return 2
        data = p.read(e)
        if len(sys.argv) > 4:
            open(sys.argv[4], 'wb').write(data)
            print('# wrote', sys.argv[4], len(data))
        else:
            sys.stdout.buffer.write(data)
    p.close()
    return 0


if __name__ == '__main__':
    sys.exit(main())
