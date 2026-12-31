/* host stub：SceAudiodec 的接口形状与真机头文件一致，
 * 但解码结果由 audio_sim.c 里的假解码器产生（不真的解 MP3）。 */
#ifndef STUB_PSP2_AUDIODEC_H
#define STUB_PSP2_AUDIODEC_H

#include "psp2/types.h"

#define SCE_AUDIODEC_ALIGNMENT_SIZE 0x100U
#define SCE_AUDIODEC_WORD_LENGTH_16BITS 16
#define SCE_AUDIODEC_MP3_MAX_SAMPLES 1152
#define SCE_AUDIODEC_MP3_MAX_ES_SIZE 1441
#define SCE_AUDIODEC_TYPE_MP3 0x1004U
#define SCE_AUDIODEC_MP3_MPEG_VERSION_1 3

typedef struct { SceUInt32 size; SceUInt32 totalStreams; } SceAudiodecInitStreamParam;
typedef union { SceUInt32 size; SceAudiodecInitStreamParam mp3; } SceAudiodecInitParam;

typedef struct { SceUInt32 size; SceUInt32 ch; SceUInt32 version; } SceAudiodecInfoMp3;
typedef union { SceUInt32 size; SceAudiodecInfoMp3 mp3; } SceAudiodecInfo;

typedef struct {
	SceUInt32 size;
	SceInt32 handle;
	unsigned char *pEs;
	SceUInt32 inputEsSize;
	SceUInt32 maxEsSize;
	void *pPcm;
	SceUInt32 outputPcmSize;
	SceUInt32 maxPcmSize;
	SceUInt32 wordLength;
	SceAudiodecInfo *pInfo;
} SceAudiodecCtrl;

int sceAudiodecInitLibrary(SceUInt32 codecType, SceAudiodecInitParam *p);
int sceAudiodecTermLibrary(SceUInt32 codecType);
int sceAudiodecCreateDecoder(SceAudiodecCtrl *c, SceUInt32 codecType);
int sceAudiodecDeleteDecoder(SceAudiodecCtrl *c);
int sceAudiodecDecode(SceAudiodecCtrl *c);
int sceAudiodecClearContext(SceAudiodecCtrl *c);

#endif
