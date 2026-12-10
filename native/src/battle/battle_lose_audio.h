/* battle_lose_audio.h —— 失败演出的音效时间轴（纯逻辑，可脱离 VitaSDK 编译）
 *
 * 依据：resources/pvz_src/TowerDefenseZombieWon.cs::LevelFail()
 *   AudioManager.Instance.AudioStopAll();                       // 立刻停掉全部音轨
 *   AudioManager.Instance.AudioPlay("ZombieWon", TYPE.MUSIC);   // t=0
 *   ... CreateTween().TweenProperty(ColorRect,"modulate:a",0.5,1.0)
 *   await CreateTimer(2.0, ...);
 *   AudioManager.Instance.AudioPlay("CrazyDaveScream", TYPE.MUSIC);  // t=2.0
 *   ShakeSprite();                                             // 5 x 0.05s, +-10px
 *   ... AnimeCompleted("Idle") -> 隐藏精灵 + DialogCreate("BattleFail")
 *
 * 音频注册表（pck: Asset/Config/Audio/AudioResource.json）：
 *   "ZombieWon"        -> uid://bwuxsppxk1aqa = Asset/Audio/BGM/ZombieWon.ogg
 *   "CrazyDaveScream"  -> uid://xa331u64glfe = CrazyDaveScream.tres，
 *                         其类型是 AudioStreamRandomizer，streams 只有
 *                         CrazyDaveScream1.ogg / CrazyDaveScream2.ogg。
 *   所以「惨叫」实际播的是两个 ~1.45s 短音之一，不是同名的 2.78s 长音；
 *   C 侧用 audio_sfx_play_names() 轮播两个变体（Godot Randomizer 默认
 *   PLAYBACK_RANDOM_NO_REPEATS，轮播同样保证相邻两次不重复）。
 *
 * 这里只做「该发哪个事件」的判定，不调用音频 API：host probe 可以直接
 * gcc 编这个头文件跑完整时间线。真正播放在 battle.c 里，方便在编译时
 * 用桩替换。 */
#ifndef BATTLE_LOSE_AUDIO_H
#define BATTLE_LOSE_AUDIO_H

typedef struct {
	int stage;   /* 0=未进入失败 / 1=已播 ZombieWon / 2=已播惨叫 */
} BattleLoseAudio;

#define LOSE_AUDIO_EV_NONE          0
#define LOSE_AUDIO_EV_START         1  /* AudioStopAll + ZombieWon */
#define LOSE_AUDIO_EV_SCREAM        2  /* CrazyDaveScream1/2 */
#define LOSE_AUDIO_EV_START_SCREAM  3  /* 存档恢复等：进场时已过惨叫点 */

#define LOSE_AUDIO_SFX_WON      "ZombieWon"
#define LOSE_AUDIO_SFX_SCREAM1  "CrazyDaveScream1"
#define LOSE_AUDIO_SFX_SCREAM2  "CrazyDaveScream2"

/* 每帧调用一次。in_lose = (world->state == ST_LOSE)，t = world->end_timer，
 * scream_at = LOSE_SCREAM_AT（battle_common.h，2.0s）。
 * 离开失败态自动复位，重开一关不会残留上一局的 stage。 */
static inline int battle_lose_audio_event(BattleLoseAudio *a, int in_lose,
                                         float t, float scream_at) {
	if (!a) return LOSE_AUDIO_EV_NONE;
	if (!in_lose) { a->stage = 0; return LOSE_AUDIO_EV_NONE; }
	if (a->stage == 0) {
		/* 正常路径：0 时刻起播。若进场景时时间轴已越过 2.0s（存档恢复 /
		 * 二次触发），把两条音同帧补上，避免只听见惨叫或永远不播。 */
		if (t >= scream_at) { a->stage = 2; return LOSE_AUDIO_EV_START_SCREAM; }
		a->stage = 1;
		return LOSE_AUDIO_EV_START;
	}
	if (a->stage == 1 && t >= scream_at) {
		a->stage = 2;
		return LOSE_AUDIO_EV_SCREAM;
	}
	return LOSE_AUDIO_EV_NONE;
}

#endif /* BATTLE_LOSE_AUDIO_H */
