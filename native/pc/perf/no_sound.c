#include <string.h>
#include "audio/audio.h"
#include "audio/audio_internal.h"
/* The diagnostic executable benchmarks rendering only; no mixer thread. */
static int volume=255;
int audio_init(void){return 0;}
void audio_shutdown(void){}
int audio_ready(void){return 0;}
void audio_logf(const char *fmt,...){(void)fmt;}
void audio_bgm_set_volume(int v){volume=v;}
int audio_bgm_volume(void){return volume;}
void audio_bgm_play(const char *t,int loop){(void)t;(void)loop;}
void audio_bgm_stop(void){}
void audio_bgm_stop_now(void){}
const char *audio_bgm_current(void){return "";}
const char *audio_bgm_track_for_level(const char *s){return s?s:"";}
void audio_bgm_init(void){}
void audio_bgm_shutdown(void){}
void audio_bgm_render(int16_t *p,int n){memset(p,0,(size_t)n*2*sizeof(*p));}
