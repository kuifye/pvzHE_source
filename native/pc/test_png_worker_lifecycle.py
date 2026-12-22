"""Compile the Vita worker against pthreads and inject failed kernel calls."""
import os
from pathlib import Path
import subprocess
import tempfile

src = Path(__file__).resolve().parents[1] / "src"
probe = r"""
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <string.h>
#include "png_decode_worker.h"
#include "sprite_pack.h"

typedef int SceUID;
typedef long long SceOff;
typedef unsigned SceSize, SceUInt;
typedef pthread_mutex_t SceKernelLwMutexWork;
typedef struct { pthread_cond_t cond; pthread_mutex_t *mutex; } SceKernelLwCondWork;
#define SCE_KERNEL_THREAD_CPU_AFFINITY_MASK_DEFAULT 0
#define SCE_O_RDONLY 1
#define SCE_SEEK_SET 0
#define SCE_SEEK_END 2

enum { NONE, MUTEX, COND, CREATE, START };
static int fail, mutexes, conds, handles, threads, started, open_calls, starts, mounted=1;
static unsigned long long now;
static pthread_t worker;
static int (*entry)(SceSize,void *);
static atomic_int live_images;
static int sceKernelCreateLwMutex(pthread_mutex_t *m,const char *n,int a,int b,void *p) {
    if(fail==MUTEX)return -1;
    assert(!mutexes && !pthread_mutex_init(m,NULL));++mutexes;return 0;
}
static int sceKernelCreateLwCond(SceKernelLwCondWork *c,const char *n,int a,pthread_mutex_t *m,void *p) {
    if(fail==COND)return -1;
    assert(!conds && !pthread_cond_init(&c->cond,NULL));c->mutex=m;++conds;return 0;
}
static void sceKernelDeleteLwMutex(pthread_mutex_t *m) {
    assert(!started && !conds && mutexes==1 && !pthread_mutex_destroy(m));--mutexes;
}
static void sceKernelDeleteLwCond(SceKernelLwCondWork *c) {
    assert(!started && conds==1 && !pthread_cond_destroy(&c->cond));--conds;
}
static void sceKernelLockLwMutex(pthread_mutex_t *m,int i,void *t){assert(!pthread_mutex_lock(m));}
static void sceKernelUnlockLwMutex(pthread_mutex_t *m,int i){assert(!pthread_mutex_unlock(m));}
static void sceKernelSignalLwCondAll(SceKernelLwCondWork *c){assert(!pthread_cond_broadcast(&c->cond));}
static void sceKernelWaitLwCond(SceKernelLwCondWork *c,void *t){assert(!pthread_cond_wait(&c->cond,c->mutex));}
static int sceKernelCreateThread(const char *n,int (*e)(SceSize,void*),int pri,int stack,int flags,int aff,void *p){
    if(fail==CREATE)return -1;
    assert(!threads);++threads;entry=e;return 7;
}
static void *run(void *p){assert(!entry(0,NULL));return NULL;}
static int sceKernelStartThread(int id,SceSize n,void *p){
    assert(id==7 && threads==1 && !started);++starts;
    if(fail==START)return -1;
    ++started;assert(!pthread_create(&worker,NULL,run,NULL));return 0;
}
static int sceKernelExitThread(int r){return r;}
static void sceKernelWaitThreadEnd(int id,int *status,void *t) {
    assert(started && id==7 && !pthread_join(worker,NULL));--started;
}
static void sceKernelDeleteThread(int id){assert(!started && id==7 && threads==1);--threads;}
static unsigned long long sceKernelGetProcessTimeWide(void){return now;}
static void sceKernelDelayThread(unsigned t){struct timespec ts={0,1000*t};nanosleep(&ts,NULL);}

struct SpritePackReader { int live; };
static SpritePackReader test_reader;
SpritePackReader *sprite_pack_reader_open(void){
    ++open_calls;
    if(!mounted)return NULL;
    assert(!handles);++handles;test_reader.live=1;return &test_reader;
}
void sprite_pack_reader_close(SpritePackReader *r){
    assert(!started && r==&test_reader && r->live && handles==1);
    r->live=0;--handles;
}
int sprite_pack_reader_color(SpritePackReader *r,const char *p){assert(r->live);return 3;}
void *sprite_pack_reader_read(SpritePackReader *r,const char *p,size_t *size){
    assert(r->live);*size=1;return malloc(1);
}
int animation_data_path(char *s,size_t cap,const char *p){return 0;}
static int sceIoOpen(const char *p,int flags,int mode){abort();}
static int sceIoRead(int fd,void *b,unsigned n){abort();}
static SceOff sceIoLseek(int fd,int n,int whence){abort();}
static void sceIoClose(int fd){abort();}
int png_cpu_decode_indexed(const void *data,size_t n,PngCpuImage *out){
    assert(data && n==1);out->pixels=malloc(1);assert(out->pixels);++live_images;
    return PNG_CPU_DECODE_OK;
}
void png_cpu_image_free(PngCpuImage *im){
    if(im->pixels){free(im->pixels);im->pixels=NULL;--live_images;}
}
#include "png_decode_worker.c"
static void stopped(void){
    assert(!png_decode_worker_running() && !threads && !started && !handles);
    assert(!mutexes && !conds && !live_images);
    PngCpuImage out={0};
    png_decode_worker_submit("test","test",1);
    assert(!png_decode_worker_wait("test",&out,NULL,1));
    unsigned queued=999;png_decode_worker_stats(NULL,NULL,NULL,NULL,NULL,&queued,NULL,NULL);
    assert(!queued);
}
static void work(void){
    assert(png_decode_worker_running() && started && handles);
    png_decode_worker_submit("one","one",1);
    PngCpuImage result={0};
    for(int i=0;i<2000 && !png_decode_worker_take("one",&result,NULL);++i)
        sceKernelDelayThread(100);
    assert(result.pixels);png_cpu_image_free(&result);
    png_decode_worker_submit("pending","pending",1);
    for(int i=0;i<2000 && !live_images;++i)sceKernelDelayThread(100);
    assert(live_images==1);
    png_decode_worker_stop();png_decode_worker_stop();stopped();
}
int main(void){
    for(fail=MUTEX;fail<=START;++fail){
        png_decode_worker_start();stopped();
        png_decode_worker_stop();now+=3000000;
        png_decode_worker_ensure_reader();stopped();
    }
    fail=START;int before=starts;png_decode_worker_start();stopped();
    now+=1999999;png_decode_worker_ensure_reader();assert(starts==before+1);
    ++now;png_decode_worker_ensure_reader();assert(starts==before+2);stopped();
    fail=NONE;now+=3000000;png_decode_worker_ensure_reader();stopped();
    png_decode_worker_start();png_decode_worker_start();work();
    fail=START;png_decode_worker_start();stopped();
    fail=NONE;now+=2000000;png_decode_worker_ensure_reader();work();
    mounted=0;png_decode_worker_start();assert(started && !handles);
    png_decode_worker_ensure_reader();int attempts=open_calls;
    mounted=1;now+=1999999;png_decode_worker_ensure_reader();assert(open_calls==attempts);
    ++now;png_decode_worker_ensure_reader();work();
    for(int i=0;i<10;++i){png_decode_worker_start();work();}
    puts("PASS worker: mutex, cond, create/start failure, bounded retry, shutdown, late reader, 13 live starts");
}
"""
with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    for header in ("io/fcntl.h", "kernel/processmgr.h", "kernel/threadmgr.h"):
        path = root / "psp2" / header
        path.parent.mkdir(parents=True, exist_ok=True)
        path.touch()
    out = root / "worker"
    flags = ["-fsanitize=address,undefined", "-fno-omit-frame-pointer"] if os.getenv("SANITIZE") else []
    subprocess.run([os.getenv("CC","cc"), "-std=c11", "-O1", "-pthread", "-Wall", "-Werror",
                    "-DPVZ_VITA_BUILD", "-DPVZ_PNG_DECODE_WORKER", *flags,
                    "-I"+str(root), "-I"+str(src/"rendering"), "-I"+str(src/"animation"),
                    "-x", "c", "-", "-o", out], input=probe, text=True, check=True)
    subprocess.run([out], cwd=tmp, check=True, timeout=20)
