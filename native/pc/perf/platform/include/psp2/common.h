#ifndef PSP2_COMMON_H
#define PSP2_COMMON_H
#include <stdint.h>
#include <stddef.h>

/* Minimal scalar typedefs mirroring the PS Vita SDK names the unmodified game
 * source expects. Only the subset actually referenced by the PC build. */
typedef int32_t  SceUID;
typedef uint32_t SceSize;
typedef int32_t  SceInt32;
typedef uint32_t SceUInt32;
typedef uint32_t SceUInt;      /* legacy alias used by some Vita sources */

/* MinGW-w64 doesn't provide memalign(); declare it so the unmodified Vita
 * source compiles with the correct prototype. The definition lives in
 * audio_shim.c (guarded the same way). glibc (native Linux build) provides it
 * via <stdlib.h>/<malloc.h>, so we only declare it here for MinGW. */
#ifdef __MINGW32__
void *memalign(size_t alignment, size_t size);
#endif

#endif /* PSP2_COMMON_H */
