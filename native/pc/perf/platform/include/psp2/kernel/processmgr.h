#ifndef PSP2_KERNEL_PROCESSMGR_H
#define PSP2_KERNEL_PROCESSMGR_H
#include <stdint.h>

typedef uint64_t SceUInt64;

/* Monotonic microsecond clock (used for frame timing & perf stats). */
SceUInt64 sceKernelGetProcessTimeWide(void);

/* Terminate the process. */
void sceKernelExitProcess(int status);

#endif /* PSP2_KERNEL_PROCESSMGR_H */
