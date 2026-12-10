#ifndef PSP2_KERNEL_THREADMGR_H
#define PSP2_KERNEL_THREADMGR_H
#include "psp2/common.h"

/* PC port is single-threaded; these exist only so the unmodified Vita source
 * (which #includes this header and calls the APIs) still compiles and links.
 * The thread shim never actually spawns a thread, so the Vita mixer thread
 * never runs and audio stays silent. */

/* ---- mutex ---- */
SceUID sceKernelCreateMutex(const char *name, int attr, int prio, void *opt);
int sceKernelLockMutex(SceUID mutex, int count, void *dummy);
int sceKernelUnlockMutex(SceUID mutex, int count);
int sceKernelDeleteMutex(SceUID mutex);

/* ---- thread ---- */
typedef int (*SceKernelThreadEntry)(SceSize args, void *argp);
#define SCE_KERNEL_THREAD_CPU_AFFINITY_MASK_DEFAULT 0

SceUID sceKernelCreateThread(const char *name, SceKernelThreadEntry entry,
                             int priority, int stackSize, int attr,
                             int affinity, void *opt);
int sceKernelStartThread(SceUID thid, SceSize argSize, void *argp);
int sceKernelWaitThreadEnd(SceUID thid, void *timeout, void *status);
int sceKernelDeleteThread(SceUID thid);

/* ---- delay ---- */
void sceKernelDelayThread(unsigned int usec);

#endif /* PSP2_KERNEL_THREADMGR_H */
