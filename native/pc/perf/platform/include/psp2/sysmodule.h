#ifndef PSP2_SYSMODULE_H
#define PSP2_SYSMODULE_H
#include "psp2/common.h"

/* System module id referenced by the audio subsystem. The value is irrelevant
 * on PC; the shim always reports success. */
#define SCE_SYSMODULE_AUDIOCODEC 0x80000001

/* Load a system module. PC shim: always succeeds. */
int sceSysmoduleLoadModule(int id);

#endif /* PSP2_SYSMODULE_H */
