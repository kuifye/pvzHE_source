/* 死灵法师施法动作表 —— v190 手工维护
 *
 * 三只法师（Necromancer / NecromancerB / NecromancerG）在 .res 里各有自己的
 * 施法剪辑，全套都是 25 帧 @12fps：
 *   ZombieNecromancer  剪辑名 "Spawn"    （举杖召唤骷髅）
 *   ZombieNecromancerB 剪辑名 "Shooting" （举杖强化友军：黄色光球）
 *   ZombieNecromancerG 剪辑名 "Shooting" （举杖治疗友军：绿色光球）
 * 运行时统一走显示专用状态 ZS_NECRO_SPAWN，按 ZSPR[type].folder 选条。
 *
 * 为什么单独一条表而不是加进 ZSPR/ZSCLIP：
 *   zombie_sprites_data.h 与 zombie_clip_catalog.h 是**手工合并版**
 *   （785 clips / 199 行），handle_bake/README.md 明令禁止重排或追加
 *   ZSPR[] / ZSCLIP[] —— 全量重烘焙会让 ZSPR[type] 与 TD_ZOMBIE_DEFS[type]
 *   全盘错位。所以这里照 DISCO / DIGGER / BUNGI 的先例，做成「显示专用状态
 *   + 独立条表」：运行时状态号在 ZS_NSTATES 之外，取条走 zs_pick 的专用分支。
 *
 * 条带由 tools/export_zombie_crater_art.py 从 pck 烘出，**按各角色已有 Walk
 * 条带的单帧尺寸**等比缩放（204x211 / 299x327 / 283x287），因此直接复用
 * ZSPR 的 ref_cx / foot_y / ref_h 定位，不需要另立缩放口径。
 * 注意烘焙管线的缩放系数是按角色不同的（N≈0.907、B≈1.294、G≈1.225），
 * 不要假设三个角色共用一个 cell 尺寸。
 */
#ifndef ZOMBIE_NECRO_CLIPS_H
#define ZOMBIE_NECRO_CLIPS_H

static const struct ZSClip NECRO_EXTRA_CLIPS[] = {
	/* 0 */ { "zombies/ZombieNecromancer/ZombieNecromancer_Spawn.png",
	          NECRO_SPAWN_FRAMES, 0, NECRO_SPAWN_FPS, -1 },
	/* 1 */ { "zombies/ZombieNecromancerB/ZombieNecromancerB_Shooting.png",
	          NECRO_SPAWN_FRAMES, 0, NECRO_SPAWN_FPS, -1 },
	/* 2 */ { "zombies/ZombieNecromancerG/ZombieNecromancerG_Shooting.png",
	          NECRO_SPAWN_FRAMES, 0, NECRO_SPAWN_FPS, -1 },
};

#define NECRO_EXTRA_CLIP_COUNT 3

/* folder -> NECRO_EXTRA_CLIPS 下标；-1 = 这只僵尸不是法师三兄弟。 */
static inline int necro_clip_index(const char *folder) {
	if (!folder) return -1;
	if (!strcmp(folder, "ZombieNecromancer"))  return 0;
	if (!strcmp(folder, "ZombieNecromancerB")) return 1;
	if (!strcmp(folder, "ZombieNecromancerG")) return 2;
	return -1;
}

#endif
