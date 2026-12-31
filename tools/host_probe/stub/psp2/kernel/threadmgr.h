#ifndef STUB_PSP2_THREADMGR_H
#define STUB_PSP2_THREADMGR_H
#include "psp2/types.h"
SceUID sceKernelCreateMutex(const char *name, unsigned int attr, int count, void *opt);
int sceKernelDeleteMutex(SceUID uid);
int sceKernelLockMutex(SceUID uid, int count, unsigned int *timeout);
int sceKernelUnlockMutex(SceUID uid, int count);
#endif
