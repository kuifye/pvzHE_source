#ifndef PSP2_AUDIOOUT_H
#define PSP2_AUDIOOUT_H
#include "psp2/common.h"

#define SCE_AUDIO_OUT_PORT_TYPE_MAIN  0
#define SCE_AUDIO_OUT_PORT_TYPE_BGM   1
#define SCE_AUDIO_OUT_PORT_TYPE_VOICE 2
#define SCE_AUDIO_OUT_MODE_STEREO     0
#define SCE_AUDIO_OUT_MAX_VOL         0x8000
#define SCE_AUDIO_VOLUME_0DB          0x8000   /* same scale as MAX_VOL */
#define SCE_AUDIO_VOLUME_0DB_LOG      0
#define SCE_AUDIO_VOLUME_FLAG_L_CH    0x1
#define SCE_AUDIO_VOLUME_FLAG_R_CH    0x2

SceUID sceAudioOutOpenPort(int type, int len, int rate, int mode);
int sceAudioOutOutput(SceUID port, const void *buf);
int sceAudioOutSetVolume(SceUID port, int ch, int vol[2]);
int sceAudioOutReleasePort(SceUID port);

#endif /* PSP2_AUDIOOUT_H */
