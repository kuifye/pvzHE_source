/* psp2/ctrl.h —— PC 移植垫片：只提供游戏用到的 SCE_CTRL_* 位定义。
 * 原 Vita 头里的 SceCtrlData 等结构体此处也给出，供可能的引用。 */
#ifndef PVZ_PC_PSP2_CTRL_H
#define PVZ_PC_PSP2_CTRL_H

#define SCE_CTRL_SELECT      0x00000001
#define SCE_CTRL_L3          0x00000002
#define SCE_CTRL_R3          0x00000004
#define SCE_CTRL_START       0x00000008
#define SCE_CTRL_UP          0x00000010
#define SCE_CTRL_RIGHT       0x00000020
#define SCE_CTRL_DOWN        0x00000040
#define SCE_CTRL_LEFT        0x00000080
#define SCE_CTRL_LTRIGGER    0x00000100
#define SCE_CTRL_RTRIGGER    0x00000200
#define SCE_CTRL_L2          0x00000400
#define SCE_CTRL_R2          0x00000800
#define SCE_CTRL_TRIANGLE    0x00001000
#define SCE_CTRL_CIRCLE      0x00002000
#define SCE_CTRL_CROSS       0x00004000
#define SCE_CTRL_SQUARE      0x00008000

#define SCE_CTRL_MODE_ANALOG 1

typedef struct SceCtrlData {
    unsigned int buttons;
    unsigned char lx, ly;
    unsigned char rx, ry;
    unsigned int reserved[9];
} SceCtrlData;

#endif /* PVZ_PC_PSP2_CTRL_H */
