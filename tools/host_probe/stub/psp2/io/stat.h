#ifndef STUB_PSP2_IO_STAT_H
#define STUB_PSP2_IO_STAT_H
#include "psp2/types.h"
typedef struct { int dummy; } SceIoStat;
int sceIoGetstat(const char *file, SceIoStat *stat);
#endif
