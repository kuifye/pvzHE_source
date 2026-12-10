/* audio_sfx.h —— 音效（SFX）播放
 *
 * 与 BGM 的设计取向不同：BGM 是大文件长播放，走 MP3 硬解 + 流式；
 * 音效是短促、高频、可叠放，全部**离线解码成 PCM 常驻内存**，运行时只做
 * 整数混音。好处是没有解码线程、没有多解码器实例、没有 I/O 延迟，
 * 音频线程不会被磁盘抖动影响。
 *
 * 命名用原作的逻辑名（AudioResource.json 里的 124 条），
 * 名字到文件的映射由 tools/gen_sfx_pcm.py 生成到 sfx_pcm_table.h。
 *
 * 所有函数在 audio_sfx_init() 失败时都是安全的空操作。
 */
#ifndef AUDIO_SFX_H
#define AUDIO_SFX_H

#include <stdint.h>   /* int16_t（audio_sfx_mix 参数）；此前靠调用方先包含，host 探针会挂 */

/* 载入常驻 PCM。由 audio_init() 调用，不要自己调。 */
void audio_sfx_init(void);
void audio_sfx_shutdown(void);

/* 播放一个逻辑名（如 "Chomp"）。找不到名字时记一次日志后静默返回。
 * 由游戏线程调用，内部只做入队，不会阻塞。 */
void audio_sfx_play(const char *name);

/* 播放一组编号变体中的随机一个（base0 .. base(count-1)）。
 * 原作这些是 AudioStreamRandomizer，固定播同一个会显得机械。 */
void audio_sfx_play_pick(const char *base, int count);

/* 从显式名字列表里轮播一个（Chomp 变体专用：避免同名去重吞掉连续拍，见 .c）。 */
void audio_sfx_play_names(const char *const *names, int count);

/* v96：弹丸专属命中音。原作 BulletField.PlaySplatData() 直接播
 * config.splatAudio；只有部分弹种在 .tres 里写了这个字段。
 * 返回 NULL = 该弹种没写，调用方自行回退到 SplatNormal0..2。
 * 表由 tools/gen_splat_table.py 生成（sfx_splat_table.h）。 */
const char *audio_sfx_splat_for(const char *ptype);

/* v97：植物的爆炸音。plant = TD_PLANTS[].saveName。
 * fire_method = 该植物的 explodeMethod 是否属于「火焰型」（行/列/十字/斜线），
 * 火焰型统一给 ExplodeJalapeno（原作 CreateJalapenoFire -> PlayFireExplodeEffects）。
 * 表由 tools/gen_plant_sfx.py 生成（sfx_plant_table.h），表里没有的植物
 * 回退到 ExplodeCherrybomb —— 也就是 ExplodeComponentDefinition.cs:143 的默认值。 */
const char *audio_sfx_explode_for(const char *plant, int fire_method);

/* 同上，带单次音量（0..255，128 = 原始音量）。 */
void audio_sfx_play_vol(const char *name, int vol);

/* 跨场景延续版：场景切换的 stop_all 不掐它（开场语音用，见 .c 注释）。 */
void audio_sfx_play_carry(const char *name);
void audio_sfx_play_carry_vol(const char *name, int vol, int carry);

/* 停掉全部正在响的音效（场景切换时用）。 */
void audio_sfx_stop_all(void);

/* 全局音效音量（0..255）。 */
void audio_sfx_set_volume(int vol);
int  audio_sfx_volume(void);

/* 已载入的音效个数，0 表示不可用。 */
int  audio_sfx_loaded(void);

/* 由混音线程调用：把在响的音效叠加进 dst（dst 里已有 BGM 数据）。 */
void audio_sfx_mix(int16_t *dst, int frames);

#endif
