#ifndef PSP2_TOUCH_H
#define PSP2_TOUCH_H
#include <stdint.h>

typedef struct SceTouchReport {
    uint8_t  id;
    uint8_t  reserve;
    uint16_t x;
    uint16_t y;
    uint8_t  pressure;
    uint8_t  touchWidth;
    uint8_t  touchHeight;
    uint8_t  reserve2;
} SceTouchReport;

typedef struct SceTouchData {
    uint64_t     timeStamp;
    uint32_t     status;
    uint32_t     reportNum;
    int32_t      op;
    SceTouchReport report[64];
} SceTouchData;

#define SCE_TOUCH_PORT_FRONT 0
#define SCE_TOUCH_PORT_BACK  1
#define SCE_TOUCH_SAMPLING_STATE_START 1
#define SCE_TOUCH_SAMPLING_STATE_STOP  0

int sceTouchSetSamplingState(int port, int state);
int sceTouchPeek(int port, SceTouchData *pData, int n);

#endif /* PSP2_TOUCH_H */
