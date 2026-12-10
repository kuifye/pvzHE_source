#ifndef PSP2_CTRL_H
#define PSP2_CTRL_H
#include <stdint.h>

typedef uint32_t SceCtrlButtons;

typedef struct SceCtrlData {
    uint32_t timeStamp;
    uint32_t buttons;
    uint8_t  lx, ly;
    uint8_t  rx, ry;
    uint8_t  lt, rt;
    uint8_t  reserved[8];
} SceCtrlData;

typedef enum {
    SCE_CTRL_MODE_DIGITAL = 0,
    SCE_CTRL_MODE_ANALOG  = 1
} SceCtrlMode;

/* Standard Vita button bits (subset actually used by the game). */
#define SCE_CTRL_SELECT      0x0001
#define SCE_CTRL_L3          0x0002
#define SCE_CTRL_R3          0x0004
#define SCE_CTRL_START       0x0008
#define SCE_CTRL_UP          0x0010
#define SCE_CTRL_RIGHT       0x0020
#define SCE_CTRL_DOWN        0x0040
#define SCE_CTRL_LEFT        0x0080
#define SCE_CTRL_LTRIGGER    0x0100
#define SCE_CTRL_RTRIGGER    0x0200
#define SCE_CTRL_L2          0x0400
#define SCE_CTRL_R2          0x0800
#define SCE_CTRL_TRIANGLE    0x1000
#define SCE_CTRL_CIRCLE      0x2000
#define SCE_CTRL_CROSS       0x4000
#define SCE_CTRL_SQUARE      0x8000
#define SCE_CTRL_L SCE_CTRL_LTRIGGER
#define SCE_CTRL_R SCE_CTRL_RTRIGGER

int sceCtrlSetSamplingMode(int mode);
int sceCtrlPeekBufferPositive(int port, SceCtrlData *pad, int count);

#endif /* PSP2_CTRL_H */
