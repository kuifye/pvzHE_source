#ifndef AUDIO_SETTINGS_H
#define AUDIO_SETTINGS_H
/* Device-wide volumes, shared by player profiles. 0..255; zero mutes. */
void audio_settings_load(void);
int audio_settings_volume(int channel);
void audio_settings_set(int channel,int volume);
int audio_settings_difficulty(void);
void audio_settings_set_difficulty(int tier);
int audio_settings_save(void);
#endif
