"""Exercise Vita-budget SpritePack reads, including the one-use IHDR prefix."""
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import zlib

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from pvztool.sprite_pack import pack


def png(red):
    def chunk(kind, data):
        return (struct.pack(">I", len(data)) + kind + data
                + struct.pack(">I", zlib.crc32(kind + data)))

    header = struct.pack(">IIBBBBB", 64, 32, 8, 6, 0, 0, 0)
    row = b"\0" + bytes([red, 2, 3, 255]) * 64
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header)
            + chunk(b"IDAT", zlib.compress(row * 32)) + chunk(b"IEND", b""))


PROBE = r'''
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int pvz_perf_old_p8, pvz_perf_compact_palettes;
static _Thread_local unsigned seeks, short_once;
static _Thread_local size_t bytes_read;
static int count_seek(FILE *file, long offset, int origin) {
    ++seeks;
    return fseek(file,offset,origin);
}
static size_t count_read(void *dst, size_t size, size_t n, FILE *file) {
    if (short_once && n) { --n; short_once=0; }
    size_t got=fread(dst,size,n,file);
    bytes_read+=got*size;
    return got;
}
#define fseek count_seek
#define fread count_read
#define SPRITE_PACK_PATH "sprite_pages.pak"
#include "sprite_pack.c"
#undef fseek
#undef fread

#define A "a__part0.png"
#define B "b__part0.png"
#define BAD_BODY "body__part0.png"
#define BAD_PREFIX "prefix__part0.png"
#define BAD_SIZE "size__part0.png"
static void clear_counts(void) { seeks=0; bytes_read=0; }
static void reopen(void) {
    sprite_pack_reset();
    assert(sprite_pack_probe_cached(A,NULL)==-1);
    assert(sprite_pack_probe("missing",NULL)==0); /* isolate index IO */
    clear_counts();
}
static void probe(const char *name) {
    unsigned long long gpu=0, resident=0;
    clear_counts();
    assert(sprite_pack_probe(name,&gpu)==1 && gpu==262144);
    assert(sprite_pack_probe_cached(name,&resident)==1 && resident==gpu);
    assert(sprite_pack_resident_model_cached(name,&resident)==1 && resident==gpu);
    assert(seeks==1 && bytes_read==26);
}
static void read_from(SpritePackReader *reader, const char *name, int reuse, int valid) {
    /* The original loose page is the oracle. Only the production reader is metered. */
    FILE *loose=fopen(name,"rb");
    assert(loose);
    unsigned char expected[1024];
    size_t n=fread(expected,1,sizeof expected,loose);
    assert(feof(loose) && n>26);
    fclose(loose);
    clear_counts();
    size_t length=0;
    void *buf=reader ? sprite_pack_reader_read(reader,name,&length) : sprite_pack_read(name,&length);
    assert(seeks==(unsigned)!reuse && bytes_read==n-(reuse?26:0));
    if (valid) assert(buf && length==n && !memcmp(buf,expected,n));
    else assert(!buf && !length);
    free(buf);
}
static void read_page(const char *name, int reuse, int valid) {
    read_from(NULL,name,reuse,valid);
}
static void *background(void *arg) {
    SpritePackReader *reader=arg;
    for(int i=0;i<2000;++i) {
        const char *name=(i&1)?B:A;
        assert(sprite_pack_reader_color(reader,name)==6);
        read_from(reader,name,1,1);
    }
    return NULL;
}
int main(void) {
    reopen();
    probe(A);
    clear_counts();
    assert(sprite_pack_probe(A,NULL)==1 && sprite_pack_probe("missing",NULL)==0);
    assert(!sprite_pack_read("missing",NULL) && seeks==0 && bytes_read==0);
    read_page(A,1,1);       /* one seek for probe + read, no duplicate prefix */
    read_page(A,0,1);       /* consumed exactly once */
    read_page(B,0,1);       /* direct read, never probed */

    reopen();
    probe(A); probe(B);
    read_page(A,0,1); read_page(B,0,1);
    reopen();
    probe(A); probe(B);
    assert(sprite_pack_probe(A,NULL)==1); /* cached estimate must not move B */
    read_page(B,1,1);
    reopen();
    probe(A); read_page(B,0,1); read_page(A,0,1);
    reopen();
    probe(A); assert(sprite_pack_probe(BAD_SIZE,NULL)==-1);
    read_page(A,0,1);       /* even a failed probe may have moved the cursor */

    reopen();
    probe(A);
    short_once=1;
    assert(!sprite_pack_read(A,NULL));
    read_page(A,0,1);       /* short read invalidates prefix; retry from start */
    reopen();
    probe(A); reopen(); read_page(A,0,1);
    probe(BAD_BODY); read_page(BAD_BODY,1,0); read_page(BAD_BODY,0,0);
    probe(BAD_PREFIX); read_page(BAD_PREFIX,1,0);
    reopen();
    SpritePackReader *reader=sprite_pack_reader_open();
    assert(reader);
    probe(A);
    read_from(reader,A,0,1); /* no probe on this cursor */
    assert(sprite_pack_reader_color(reader,B)==6);
    read_page(A,1,1);
    read_from(reader,B,1,1);
    assert(sprite_pack_reader_color(reader,A)==6);
    probe(B);
    read_from(reader,B,0,1);
    read_page(B,1,1);
    read_from(reader,A,0,1);
    assert(sprite_pack_reader_color(reader,BAD_PREFIX)==6);
    read_from(reader,BAD_PREFIX,1,0);
    assert(sprite_pack_reader_color(reader,A)==6);
    short_once=1;
    assert(!sprite_pack_reader_read(reader,A,NULL));
    read_from(reader,A,0,1);
    pthread_t thread;
    assert(!pthread_create(&thread,NULL,background,reader));
    for(int i=0;i<2000;++i) {
        const char *name=(i&1)?A:B;
        /* Force a fresh main-thread prefix while the other cursor is live. */
        gpu_estimates[find_loaded(name)-entries]=0;
        probe(name);
        read_page(name,1,1);
    }
    assert(!pthread_join(thread,NULL));
    sprite_pack_reader_close(reader);
    sprite_pack_reset();
    assert(!rename(SPRITE_PACK_PATH,"not-mounted"));
    assert(!sprite_pack_reader_open() && !sprite_pack_probe(A,NULL));
    assert(!rename("not-mounted",SPRITE_PACK_PATH));
    reader=sprite_pack_reader_open();assert(reader);
    read_from(reader,A,0,1);
    sprite_pack_reader_close(reader);
    sprite_pack_reset();
    puts("PASS Vita-budget pack: 4000 simultaneous reads, cursor isolation, short read, reset, late mount, CRC");
    return 0;
}
'''

with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    data = root / "PVZH"
    data.mkdir()
    for i, name in enumerate(("a", "b", "body", "prefix", "size")):
        (data / f"{name}__part0.png").write_bytes(png(i))
    entries = pack(data)["entries"]
    bundle = data / "sprite_pages.pak"
    damaged = bytearray(bundle.read_bytes())
    # Modify only packed bytes, leaving the original index checksums in place.
    for name, pos in (("body", 42), ("prefix", 24), ("size", 19)):
        damaged[entries[f"{name}__part0.png"][1] + pos] ^= 1
    bundle.write_bytes(damaged)
    exe = root / "reader"
    subprocess.run([
        os.getenv("CC", "cc"), "-O2", "-std=c11", "-pthread", "-DPVZ_PERF_VITA_BUDGET",
        *(["-fsanitize=address,undefined", "-fno-omit-frame-pointer"] if os.getenv("SANITIZE") else []),
        "-I" + str(ROOT / "native/src/animation"),
        "-I" + str(ROOT / "native/pc/perf/platform/include"),
        "-x", "c", "-", "-lz", "-o", exe,
    ], input=PROBE, text=True, check=True)
    subprocess.run([exe], cwd=data, check=True, timeout=30)
