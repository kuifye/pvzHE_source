#ifndef PSP2_KERNEL_SYSMEM_H
#define PSP2_KERNEL_SYSMEM_H
#include <stdint.h>

typedef int32_t SceUID;

typedef enum SceKernelMemBlockType {
    SCE_KERNEL_MEMBLOCK_TYPE_USER_RW                = 0x0CUL,
    SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE        = 0x0DUL,
    SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW          = 0x0EUL,
    SCE_KERNEL_MEMBLOCK_TYPE_USER_MAIN_PHYCONT_RW   = 0x0FUL,
    SCE_KERNEL_MEMBLOCK_TYPE_USER_MAIN_PHYCONT_NC_RW = 0x10UL
} SceKernelMemBlockType;

typedef struct SceKernelFreeMemorySizeInfo {
    int size;
    int size_user;
    int size_cdram;
    int size_phycont;
} SceKernelFreeMemorySizeInfo;

typedef struct SceKernelMemBlockInfo {
    int size;
    void *mappedBase;
    unsigned int mappedSize;
    unsigned int alignment;
    int type;
    int attribs;
} SceKernelMemBlockInfo;

/* PC shim: reports a fixed, generous model so admission gates stay open.
 * It is NOT the host's real free memory and must not be read as such. */
int sceKernelGetFreeMemorySize(SceKernelFreeMemorySizeInfo *info);
int sceKernelGetMemBlockInfoByAddr(void *ptr, SceKernelMemBlockInfo *info);

#endif /* PSP2_KERNEL_SYSMEM_H */
