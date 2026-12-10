/* audio.h —— 运行时音频对外接口
 *
 * 分层：
 *   audio.c      输出端口 + 混音线程（唯一会阻塞在 sceAudioOutOutput 的地方）
 *   audio_bgm.c  BGM 流式播放（SceAudiodec MP3 硬解）+ 淡入淡出 + 循环
 *
 * 采样率固定 48000：PS Vita 的 MAIN 输出端口在 3.60 上只接受 48000Hz，
 * 离线转码已把所有素材统一到 48000，运行时零重采样。
 *
 * 所有函数在 audio_init() 失败时都是安全的空操作（audio_ready()==0）。
 */
#ifndef AUDIO_H
#define AUDIO_H

/* 初始化输出端口并启动混音线程。返回 0 成功，负值失败。 */
int audio_init(void);
void audio_shutdown(void);
int audio_ready(void);
/* Music master volume, independent of track fades and sound effects. */
void audio_bgm_set_volume(int volume);
int audio_bgm_volume(void);

/* 播放 BGM。track 是不含扩展名的曲目名，对应
 * ux0:data/PVZH/assets/game/audio/bgm/<track>.mp3（缺失时回退 app0:）。
 * 与当前曲目（含正在切换的目标）相同时直接忽略，不会重头播放。
 * loop 非 0 时循环；0 时播完即静音。 */
void audio_bgm_play(const char *track, int loop);
int audio_bgm_preload(const char *track);
int audio_bgm_preload_status(void); /* -1 failed, 0 pending, 1 ready */
void audio_bgm_start_preloaded(void);

/* 淡出并停止（不关闭设备）。 */
void audio_bgm_stop(void);

/* 立即静音并停掉当前曲目，不走 360ms 淡出。
 * 杂交版 TowerDefenseZombieWon.LevelFail() 是先 AudioStopAll() 再播 ZombieWon：
 * 关卡 BGM 必须立刻让位，否则失败 sting 的音头会被淡出尾音糊住。
 * 只给失败演出这类「硬切」用；普通切场景仍用 audio_bgm_stop()。 */
void audio_bgm_stop_now(void);

/* 当前正在播放的曲目名；无则返回空字符串。仅用于日志/调试。 */
const char *audio_bgm_current(void);

/* 关卡表 TD_LEVEL_TABLE.bgm 的逻辑键 -> 战斗主曲曲目名。
 * 未知键回退到 Grasswalk（白天前院），再找不到返回 NULL。 */
const char *audio_bgm_track_for_level(const char *level_key);

#endif
