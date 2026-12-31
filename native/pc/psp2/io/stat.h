/* psp2/io/stat.h —— PC 移植垫片：提供 SceIoStat 与 sceIoGetstat。
 * sceIoGetstat 的实现见 pc_io.c（会把 ux0:data/PVZH/ 前缀映射到本地数据目录）。 */
#ifndef PVZ_PC_PSP2_IO_STAT_H
#define PVZ_PC_PSP2_IO_STAT_H

#include <sys/stat.h>

typedef struct SceIoStat {
    int        st_mode;
    long long  st_size;
} SceIoStat;

#ifdef __cplusplus
extern "C" {
#endif
int sceIoGetstat(const char *file, SceIoStat *stat);
#ifdef __cplusplus
}
#endif

#endif /* PVZ_PC_PSP2_IO_STAT_H */
