#include "animation_data_path.h"
#include <psp2/io/stat.h>
#include <stdio.h>
int animation_data_path(char *out, size_t capacity, const char *relative) {
    if (!out || !capacity || !relative) return 0;
    int n=snprintf(out,capacity,"ux0:data/PVZH/%s",relative);
    if(n<0 || (size_t)n>=capacity) return 0;
    SceIoStat st;
    if(sceIoGetstat(out,&st)>=0) return 1;
    n=snprintf(out,capacity,"app0:%s",relative);
    return n>=0 && (size_t)n<capacity;
}
