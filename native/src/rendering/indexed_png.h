#ifndef PVZ_INDEXED_PNG_H
#define PVZ_INDEXED_PNG_H
#include <stddef.h>
#include <vita2d.h>
#ifdef PVZ_PERF_VITA_BUDGET
extern int pvz_perf_old_p8,pvz_perf_compact_palettes;
#endif
/* Admission reserves the original CDRAM layout; post-upload accounting uses
 * actual kernel blocks, including compact palettes and USER fallbacks. */
static inline int sprite_png_uses_indexed(unsigned w,unsigned h,unsigned color){
#ifdef PVZ_PERF_VITA_BUDGET
    if(pvz_perf_old_p8)return color==3 && (unsigned long long)w*h>=262144u;
#endif
    if(color!=3 || !w || !h)return 0;
    /* Compact palettes let medium pages use indexed pixels too. Admission
     * below still reserves the original 256KiB palette so migration failure
     * never makes allocation exceed the conservative preflight budget. */
    unsigned long long pixels=(((unsigned long long)w+7u)&~7ULL)*h;
    unsigned long long palette=262144u;
#if defined(PVZ_PERF_VITA_BUDGET)
    if(pvz_perf_compact_palettes)palette=4096u;
#elif PVZ_COMPACT_PALETTE
    palette=4096u;
#endif
    unsigned long long indexed=((pixels+262143u)&~262143ULL)+palette;
    unsigned long long rgba=((pixels*4u+262143u)&~262143ULL);
    return indexed<rgba;
}
static inline unsigned long long sprite_png_gpu_bytes(unsigned w,unsigned h,unsigned color){
#if defined(PVZ_VITA_BUILD) || defined(PVZ_PERF_VITA_BUDGET)
    int indexed=sprite_png_uses_indexed(w,h,color);
    unsigned long long pixels=((w+7u)&~7u)*(unsigned long long)h*(indexed?1u:4u);
    return ((pixels+262143u)&~262143ULL)+(indexed?262144u:0u);
#else
    (void)color;
    return ((w+31u)&~31u)*(unsigned long long)((h+7u)&~7u)*4u;
#endif
}
static inline unsigned long long sprite_png_resident_model(unsigned w,unsigned h,unsigned color){
#ifdef PVZ_PERF_VITA_BUDGET
 if(!pvz_perf_compact_palettes)return sprite_png_gpu_bytes(w,h,color);
#elif defined(PVZ_VITA_BUILD) && !PVZ_COMPACT_PALETTE
 return sprite_png_gpu_bytes(w,h,color);
#endif
#if defined(PVZ_VITA_BUILD) || defined(PVZ_PERF_VITA_BUDGET)
 int indexed=sprite_png_uses_indexed(w,h,color);unsigned long long pixels=((w+7u)&~7u)*(unsigned long long)h*(indexed?1u:4u);
 return ((pixels+262143u)&~262143ULL)+(indexed?4096u:0u);
#else
 return sprite_png_gpu_bytes(w,h,color);
#endif
}
vita2d_texture *sprite_load_png_buffer(void *data,size_t length);
#endif
