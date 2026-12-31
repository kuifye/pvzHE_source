/* psp2/kernel/processmgr.h —— PC 移植垫片：提供 sceKernelGetProcessTimeWide。
 * 实现见 pc_io.c（返回自启动以来的微秒数）。 */
#ifndef PVZ_PC_PSP2_KERNEL_PROCESSMGR_H
#define PVZ_PC_PSP2_KERNEL_PROCESSMGR_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
uint64_t sceKernelGetProcessTimeWide(void);
#ifdef __cplusplus
}
#endif

#endif /* PVZ_PC_PSP2_KERNEL_PROCESSMGR_H */
