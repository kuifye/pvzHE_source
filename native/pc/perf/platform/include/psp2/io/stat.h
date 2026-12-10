#ifndef PSP2_IO_STAT_H
#define PSP2_IO_STAT_H
#include <stdint.h>

typedef int64_t SceOff;

typedef struct SceIoStat {
    SceOff  st_size;
    uint32_t st_mode;
    uint64_t st_mtime;
    uint64_t st_atime;
    uint64_t st_ctime;
    char     padding[32];
} SceIoStat;

/* Creates the directory (and missing parents) under the mapped data dir. */
int sceIoMkdir(const char *dir, int mode);

/* Returns >=0 if the (mapped) path exists, <0 otherwise. */
int sceIoGetstat(const char *file, SceIoStat *stat);

#endif /* PSP2_IO_STAT_H */
