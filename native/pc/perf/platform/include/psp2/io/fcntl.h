#ifndef PSP2_IO_FCNTL_H
#define PSP2_IO_FCNTL_H
#include "psp2/common.h"

/* open() flags / whence used by the unmodified source */
#define SCE_O_RDONLY 0
#define SCE_SEEK_SET  0

/* Only sceIoMkdir is actually used by the game (in main / pc_main). The rest
 * exist for source compatibility; on PC they are no-ops that report failure so
 * the audio BGM path (which isn't ported yet) short-circuits to silence. */
int sceIoMkdir(const char *dir, int mode);
SceUID sceIoOpen(const char *file, int flags, int mode);
int sceIoClose(SceUID fd);
int sceIoRead(SceUID fd, void *buf, SceSize size);
long long sceIoLseek(SceUID fd, long long offset, int whence);

#endif /* PSP2_IO_FCNTL_H */
