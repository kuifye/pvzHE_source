#ifndef PSP2_AUDIODEC_H
#define PSP2_AUDIODEC_H
#include "psp2/common.h"

/* Constants referenced by audio_bgm.c. Values only need to be self-consistent
 * for the PC stub (the decoder shim never actually fills PCM). */
#define SCE_AUDIODEC_TYPE_MP3            2
#define SCE_AUDIODEC_WORD_LENGTH_16BITS  0
#define SCE_AUDIODEC_ALIGNMENT_SIZE      64
#define SCE_AUDIODEC_MP3_MAX_SAMPLES     1152
#define SCE_AUDIODEC_MAX_SAMPLES         1152

typedef struct SceAudiodecInfo {
    SceUInt32 size;
    SceUInt32 reserved[16];
} SceAudiodecInfo;

typedef struct SceAudiodecInfoMp3 {
    SceUInt32 size;
    SceUInt32 reserved[16];
} SceAudiodecInfoMp3;

/* Field layout must match what audio_bgm.c touches:
 *   .size .maxEsSize .pEs .inputEsSize .outputPcmSize .maxPcmSize
 *   .pPcm .wordLength .pInfo */
typedef struct SceAudiodecCtrl {
    SceUInt32 size;
    SceUInt32 maxEsSize;
    unsigned char *pEs;
    SceUInt32 inputEsSize;
    SceUInt32 outputPcmSize;
    SceUInt32 maxPcmSize;
    int16_t  *pPcm;
    SceUInt32 wordLength;
    SceAudiodecInfo *pInfo;
} SceAudiodecCtrl;

typedef struct SceAudiodecInitStreamParam {
    SceUInt32 size;
    SceUInt32 totalStreams;
    SceUInt32 reserved[8];
} SceAudiodecInitStreamParam;

/* The code accesses init.mp3.size / init.mp3.totalStreams, so mp3 is the first
 * named member of the union. */
typedef union SceAudiodecInitParam {
    SceUInt32 size;
    SceAudiodecInitStreamParam mp3;
} SceAudiodecInitParam;

int sceAudiodecInitLibrary(int type, SceAudiodecInitParam *param);
int sceAudiodecCreateDecoder(SceAudiodecCtrl *ctrl, int type);
int sceAudiodecDeleteDecoder(SceAudiodecCtrl *ctrl);
int sceAudiodecTermLibrary(int type);
int sceAudiodecDecode(SceAudiodecCtrl *ctrl);
int sceAudiodecClearContext(SceAudiodecCtrl *ctrl);

#endif /* PSP2_AUDIODEC_H */
