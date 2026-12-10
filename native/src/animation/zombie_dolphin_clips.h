/* 海豚系（Dolphinrider / DolphinDC / DolphinMJ /
 * DolphinriderGatlingPea / DolphiSN）的动作表 —— 由
 * tools/bake_dolphin_clips.py 生成，勿手改。
 *
 * 这 5 只在水里是三段动作：入水（JumpInWater）-> 水面滑行
 * （DolphinRun 循环）-> 遇植物跃起（DolphinJump，末帧丢弃海豚）。
 * 丢海豚之后按潜水条走；DolphiSN 啃食前先播 UpToEat 上浮。
 * 所有条与各自的 Walk **同 cell、同 origin**，运行时直接用 ZSPR
 * 的 ref_cx / foot_y / ref_h 定位。
 */
#ifndef ZOMBIE_DOLPHIN_CLIPS_H
#define ZOMBIE_DOLPHIN_CLIPS_H

typedef struct {
	const char *file;
	int frames;
	int loop;
	float fps;
} ZDolphinClip;

typedef struct {
	const char *folder;
	ZDolphinClip jump_in;   /* JumpInWater：跳进泳池那一下 */
	ZDolphinClip run;       /* DolphinRun：贴水面滑行（循环） */
	ZDolphinClip jump;      /* DolphinJump：跃过植物，末帧丢海豚 */
	ZDolphinClip up_eat;    /* UpToEat：潜水海豚上浮啃咬（可缺） */
} ZDolphinSet;

#define ZDOLPHIN_COUNT 5

static const ZDolphinSet ZDOLPHIN[ZDOLPHIN_COUNT] = {
	{ "ZombieDolphinrider",
	  { "zombies/ZombieDolphinrider/ZombieDolphinrider_JumpInWater.png", 45, 0, 12.0f },
	  { "zombies/ZombieDolphinrider/ZombieDolphinrider_DolphinRun.png", 5, 1, 12.0f },
	  { "zombies/ZombieDolphinrider/ZombieDolphinrider_DolphinJump.png", 23, 0, 12.0f },
	  { 0, 0, 0, 0.0f } },
	{ "ZombieDolphinDC",
	  { "zombies/ZombieDolphinDC/ZombieDolphinDC_JumpInWater.png", 45, 0, 12.0f },
	  { "zombies/ZombieDolphinDC/ZombieDolphinDC_DolphinRun.png", 5, 1, 12.0f },
	  { "zombies/ZombieDolphinDC/ZombieDolphinDC_DolphinJump.png", 23, 0, 12.0f },
	  { 0, 0, 0, 0.0f } },
	{ "ZombieDolphinMJ",
	  { "zombies/ZombieDolphinMJ/ZombieDolphinMJ_JumpInWater.png", 45, 0, 12.0f },
	  { "zombies/ZombieDolphinMJ/ZombieDolphinMJ_DolphinRun.png", 5, 1, 12.0f },
	  { "zombies/ZombieDolphinMJ/ZombieDolphinMJ_DolphinJump.png", 23, 0, 12.0f },
	  { 0, 0, 0, 0.0f } },
	{ "ZombieDolphinriderGatlingPea",
	  { "zombies/ZombieDolphinriderGatlingPea/ZombieDolphinriderGatlingPea_JumpInWater.png", 45, 0, 12.0f },
	  { "zombies/ZombieDolphinriderGatlingPea/ZombieDolphinriderGatlingPea_DolphinRun.png", 5, 1, 12.0f },
	  { "zombies/ZombieDolphinriderGatlingPea/ZombieDolphinriderGatlingPea_DolphinJump.png", 23, 0, 12.0f },
	  { 0, 0, 0, 0.0f } },
	{ "ZombieDolphiSN",
	  { "zombies/ZombieDolphiSN/ZombieDolphiSN_JumpInWater.png", 27, 0, 12.0f },
	  { "zombies/ZombieDolphiSN/ZombieDolphiSN_DolphinRun.png", 5, 1, 12.0f },
	  { "zombies/ZombieDolphiSN/ZombieDolphiSN_DolphinJump.png", 23, 0, 12.0f },
	  { "zombies/ZombieDolphiSN/ZombieDolphiSN_UpToEat.png", 12, 0, 12.0f } },
};

#endif /* ZOMBIE_DOLPHIN_CLIPS_H */
