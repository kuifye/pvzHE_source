/* host stub：只声明 audio_bgm.c 用到的 io 接口。 */
#ifndef STUB_PSP2_IO_FCNTL_H
#define STUB_PSP2_IO_FCNTL_H

#include "psp2/types.h"

#define SCE_O_RDONLY 1
#define SCE_SEEK_SET 0

SceUID sceIoOpen(const char *file, int flags, int mode);
int sceIoClose(SceUID fd);
int sceIoRead(SceUID fd, void *data, SceSize size);
long long sceIoLseek(SceUID fd, long long offset, int whence);

#endif
