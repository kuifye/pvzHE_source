/* td_packet.h — 自动生成，勿手改（tools/gen_packet_map.py）
 *
 * 杂交版的「变体僵尸」不是独立角色，而是 基础僵尸 body + Packet 装饰层：
 *   - 护甲装饰：TowerDefensePacketConfig.initArmor = ['Cone']
 *     基础僵尸动画里带预置图层 anim_cone/anim_bucket/anim_screendoor/axe，
 *     提取时单独成条（<Base>_<Clip>__armor_cone.png），运行时按同帧号叠加，
 *     护甲被打掉后停止绘制。
 *   - 植物头装饰：变体名 = 基础僵尸名 + 植物名（ZombieNormalPeaShooter）。
 *     原作是 Sprite 场景里挂一个 Head 子节点播植物动画；本移植在烘焙期
 *     把植物头贴到「无头身体」上（见 tools/compose_plant_zombies.py）。
 *   - 换色/换皮变体（黑皮、红眼）没有独立资源，直接复用基础僵尸精灵条。
 *
 * 本表同时是运行时的权威数据：bake_zombie_sprites.py 读 .json 决定
 * 每个类型用哪个精灵条、要不要叠加护甲层。
 */
#ifndef TD_PACKET_H
#define TD_PACKET_H

/* 变体的装饰方式 */
#define TD_PK_NONE   0   /* 无可用资源 */
#define TD_PK_SELF   1   /* 自带独立动画 */
#define TD_PK_ARMOR  2   /* 基础 body + 护甲层（运行时叠加） */
#define TD_PK_PLANT  3   /* 基础 body + 植物头（烘焙期合成） */
#define TD_PK_BASE   4   /* 直接复用基础僵尸的精灵条 */

typedef struct {
	const char   *variant;  /* 变体僵尸名 */
	const char   *base;     /* 基础僵尸名（用它的 body 精灵条） */
	const char   *armor;    /* 护甲条后缀：cone/bucket/screendoor/axe，空串 = 无 */
	const char   *plant;    /* 植物头来源目录名，空串 = 无 */
	unsigned char kind;     /* TD_PK_* */
} TowerDefensePacketDef;

static const TowerDefensePacketDef TD_PACKET_DEFS[] = {
	{ "ZombieAircraft", "ZombieAircraft", "", "", 1 },
	{ "ZombieAlien", "ZombieAlien", "", "", 1 },
	{ "ZombieAngel", "ZombieAngel", "", "", 1 },
	{ "ZombieAxe", "ZombieAxe", "", "", 1 },
	{ "ZombieBackup", "ZombieBackup", "", "", 1 },
	{ "ZombieBackupGargantuar", "ZombieBackupGargantuar", "", "", 1 },
	{ "ZombieBackuppaper", "ZombieBackuppaper", "", "", 1 },
	{ "ZombieBalloon", "ZombieBalloon", "", "", 1 },
	{ "ZombieBalloonBomb", "ZombieBalloonBomb", "", "", 1 },
	{ "ZombieBalloonBucket", "ZombieBalloon", "", "", 4 },
	{ "ZombieBalloonColour", "ZombieBalloonColour", "", "", 1 },
	{ "ZombieBalloonCone", "ZombieBalloon", "", "", 4 },
	{ "ZombieBalloonJackson", "ZombieBalloonJackson", "", "", 1 },
	{ "ZombieBalloonpult", "ZombieBalloonpult", "", "", 1 },
	{ "ZombieBed", "ZombieBed", "", "", 1 },
	{ "ZombieBobsledMember", "ZombieBobsledMember", "", "", 1 },
	{ "ZombieBobsledMemberRedHelmet", "ZombieBobsledMemberRedHelmet", "", "", 1 },
	{ "ZombieBobsledTeam", "", "", "", 0 },
	{ "ZombieBoss", "ZombieBoss", "", "", 1 },
	{ "ZombieBossDave", "ZombieBossDave", "", "", 1 },
	{ "ZombieBossEdgarII", "ZombieBoss", "", "", 4 },
	{ "ZombieBungi", "ZombieBungi", "", "", 1 },
	{ "ZombieBungiBin", "ZombieBungiBin", "", "", 1 },
	{ "ZombieBungiSP", "ZombieBungiSP", "", "", 1 },
	{ "ZombieCaptain", "ZombieCaptain", "", "", 1 },
	{ "ZombieCat", "ZombieCat", "", "", 1 },
	{ "ZombieCatWinterMelonCat", "ZombieCat", "", "WinterMelonCat", 3 },
	{ "ZombieCatapow", "ZombieCatapow", "", "", 1 },
	{ "ZombieCatapult", "ZombieCatapult", "", "", 1 },
	{ "ZombieChess", "ZombieChess", "", "", 1 },
	{ "ZombieChessHypnoShroomGhost", "ZombieChess", "", "HypnoShroomGhost", 3 },
	{ "ZombieCrew", "ZombieCrew", "", "", 1 },
	{ "ZombieDancer", "ZombieDancer", "", "", 1 },
	{ "ZombieDancerFire", "ZombieDancerFire", "", "", 1 },
	{ "ZombieDiamond", "ZombieDiamond", "", "", 1 },
	{ "ZombieDigger", "ZombieDigger", "", "", 1 },
	{ "ZombieDiggerGatlingPea", "ZombieDigger", "", "GatlingPea", 3 },
	{ "ZombieDiggerPotatoMine", "ZombieDigger", "", "PotatoMine", 3 },
	{ "ZombieDisco", "ZombieDisco", "", "", 1 },
	{ "ZombieDiscoFire", "ZombieDiscoFire", "", "", 1 },
	{ "ZombieDiscoGargantuar", "ZombieDiscoGargantuar", "", "", 1 },
	{ "ZombieDiscopaper", "ZombieDiscopaper", "", "", 1 },
	{ "ZombieDivineMage", "ZombieDivineMage", "", "", 1 },
	{ "ZombieDolphiSN", "ZombieDolphiSN", "", "", 1 },
	{ "ZombieDolphinDC", "ZombieDolphinDC", "", "", 1 },
	{ "ZombieDolphinMJ", "ZombieDolphinMJ", "", "", 1 },
	{ "ZombieDolphinrider", "ZombieDolphinrider", "", "", 1 },
	{ "ZombieDolphinriderGatlingPea", "ZombieDolphinrider", "", "GatlingPea", 3 },
	{ "ZombieDuck", "ZombieDuck", "", "", 1 },
	{ "ZombieDuckRider", "ZombieDuckRider", "", "", 1 },
	{ "ZombieEvoker", "ZombieEvoker", "", "", 1 },
	{ "ZombieFarmer", "ZombieFarmer", "", "", 1 },
	{ "ZombieFatGold", "ZombieFatGold", "", "", 1 },
	{ "ZombieFlag", "ZombieFlag", "", "", 1 },
	{ "ZombieFlagCone", "ZombieFlag", "cone", "", 2 },
	{ "ZombieFootball", "ZombieFootball", "", "", 1 },
	{ "ZombieFootballBlack", "ZombieFootballBlack", "", "", 1 },
	{ "ZombieFootballBlackFumeShroom", "ZombieFootballBlack", "", "FumeShroom", 3 },
	{ "ZombieFootballBlackGloomShroom", "ZombieFootballBlack", "", "GloomShroom", 3 },
	{ "ZombieFootballFumeShroom", "ZombieFootball", "", "FumeShroom", 3 },
	{ "ZombieFootballGargantuar", "ZombieFootballGargantuar", "", "", 1 },
	{ "ZombieFootballGargantuarBlack", "ZombieFootballGargantuarBlack", "", "", 1 },
	{ "ZombieFootballGargantuarBlackWhiteEyes", "ZombieFootballGargantuarBlackWhiteEyes", "", "", 1 },
	{ "ZombieFootballGloomShroom", "ZombieFootball", "", "GloomShroom", 3 },
	{ "ZombieFootballImp", "ZombieFootballImp", "", "", 1 },
	{ "ZombieFootballImpBlack", "ZombieFootballImpBlack", "", "", 1 },
	{ "ZombieFootballImpBlackWhiteEyes", "ZombieFootballImpBlackWhiteEyes", "", "", 1 },
	{ "ZombieGardener", "ZombieGardener", "", "", 1 },
	{ "ZombieGargantuar", "ZombieGargantuar", "", "", 1 },
	{ "ZombieGargantuarArmed", "ZombieGargantuar", "", "", 4 },
	{ "ZombieGargantuarDiamond", "ZombieGargantuarDiamond", "", "", 1 },
	{ "ZombieGargantuarDigger", "ZombieGargantuarDigger", "", "", 1 },
	{ "ZombieGargantuarGD", "ZombieGargantuarGD", "", "", 1 },
	{ "ZombieGargantuarGloompult", "ZombieGargantuar", "", "Gloompult", 3 },
	{ "ZombieGargantuarPaper", "ZombieGargantuarPaper", "", "", 1 },
	{ "ZombieGargantuarPresentBox", "ZombieGargantuar", "", "PresentBox", 3 },
	{ "ZombieGargantuarRedEyes", "ZombieGargantuarRedEyes", "", "", 1 },
	{ "ZombieGargantuarRedEyesArmed", "ZombieGargantuarRedEyes", "", "", 4 },
	{ "ZombieGargantuarWallnutZ", "ZombieGargantuar", "", "WallnutZ", 3 },
	{ "ZombieGargantuarZamboni", "ZombieGargantuarZamboni", "", "", 1 },
	{ "ZombieGargantuarZamboniRedEyes", "ZombieGargantuarZamboniRedEyes", "", "", 1 },
	{ "ZombieGhost", "ZombieGhost", "", "", 1 },
	{ "ZombieGuardMage", "ZombieGuardMage", "", "", 1 },
	{ "ZombieHypno", "ZombieHypno", "", "", 1 },
	{ "ZombieHypnotist", "ZombieHypnotist", "", "", 1 },
	{ "ZombieImp", "ZombieImp", "", "", 1 },
	{ "ZombieImpCloud", "ZombieImpCloud", "", "", 1 },
	{ "ZombieImpDiamond", "ZombieImpDiamond", "", "", 1 },
	{ "ZombieImpDigger", "ZombieImpDigger", "", "", 1 },
	{ "ZombieImpDiggerSpike", "ZombieImpDiggerSpike", "", "", 1 },
	{ "ZombieImpHypnoShroom", "ZombieImp", "", "HypnoShroom", 3 },
	{ "ZombieImpPeashooterSingle", "ZombieImp", "", "PeaShooterSingle", 3 },
	{ "ZombieImpPeashooterZ", "ZombieImp", "", "PeashooterZ", 3 },
	{ "ZombieImpPresentBox", "ZombieImp", "", "PresentBox", 3 },
	{ "ZombieImpPuffShroom", "ZombieImp", "", "PuffShroom", 3 },
	{ "ZombieImpScaredy", "ZombieImpScaredy", "", "", 1 },
	{ "ZombieImpSeaShroom", "ZombieImp", "", "SeaShroom", 3 },
	{ "ZombieImpSkeleton", "ZombieImpSkeleton", "", "", 1 },
	{ "ZombieImpSnail", "ZombieImpSnail", "", "", 1 },
	{ "ZombieImpSunShroom", "ZombieImp", "", "SunShroom", 3 },
	{ "ZombieImpSunpult", "ZombieImp", "", "Sunpult", 3 },
	{ "ZombieImppult", "ZombieImppult", "", "", 1 },
	{ "ZombieJackGene", "ZombieJackGene", "", "", 1 },
	{ "ZombieJackbox", "ZombieJackbox", "", "", 1 },
	{ "ZombieJackson", "ZombieJackson", "", "", 1 },
	{ "ZombieJacksonX", "ZombieJacksonX", "", "", 1 },
	{ "ZombieKangaroo", "ZombieKangaroo", "", "", 1 },
	{ "ZombieLadder", "ZombieLadder", "", "", 1 },
	{ "ZombieLadderFB", "ZombieLadderFB", "", "", 1 },
	{ "ZombieLadderFumeShroom", "ZombieLadder", "", "FumeShroom", 3 },
	{ "ZombieLadderGloomShroom", "ZombieLadder", "", "GloomShroom", 3 },
	{ "ZombieLadderPult", "ZombieLadderPult", "", "", 1 },
	{ "ZombieMagicSoul", "ZombieMagicSoul", "", "", 1 },
	{ "ZombieMagicYeti", "ZombieMagicYeti", "", "", 1 },
	{ "ZombieMagnetic", "ZombieMagnetic", "", "", 1 },
	{ "ZombieMagnetron", "ZombieMagnetron", "", "", 1 },
	{ "ZombieMerchant", "ZombieMerchant", "", "", 1 },
	{ "ZombieNano", "ZombieNano", "", "", 1 },
	{ "ZombieNecromancer", "ZombieNecromancer", "", "", 1 },
	{ "ZombieNecromancerB", "ZombieNecromancerB", "", "", 1 },
	{ "ZombieNecromancerG", "ZombieNecromancerG", "", "", 1 },
	{ "ZombieNormal", "ZombieNormal", "", "", 1 },
	{ "ZombieNormalBucket", "ZombieNormal", "bucket", "", 2 },
	{ "ZombieNormalCabbagepult", "ZombieNormal", "", "Cabbagepult", 3 },
	{ "ZombieNormalChomper", "ZombieNormal", "", "Chomper", 3 },
	{ "ZombieNormalCobCannon", "ZombieNormal", "", "CobCannon", 3 },
	{ "ZombieNormalCone", "ZombieNormal", "cone", "", 2 },
	{ "ZombieNormalCornpult", "ZombieNormal", "", "Cornpult", 3 },
	{ "ZombieNormalDoomShroom", "ZombieNormal", "", "DoomShroom", 3 },
	{ "ZombieNormalFireTallnut", "ZombieNormal", "", "FireTallnut", 3 },
	{ "ZombieNormalFirenut", "ZombieNormal", "", "Firenut", 3 },
	{ "ZombieNormalGatlingPea", "ZombieNormal", "", "GatlingPea", 3 },
	{ "ZombieNormalIceTallnut", "ZombieNormal", "", "IceTallnut", 3 },
	{ "ZombieNormalIcenut", "ZombieNormal", "", "Icenut", 3 },
	{ "ZombieNormalJalapeno", "ZombieNormal", "", "Jalapeno", 3 },
	{ "ZombieNormalJalatorch", "ZombieNormal", "", "JalaTorch", 3 },
	{ "ZombieNormalLmitater", "ZombieNormal", "", "Imitater", 3 },
	{ "ZombieNormalMelonpult", "ZombieNormal", "", "Melonpult", 3 },
	{ "ZombieNormalPeaShooter", "ZombieNormal", "", "PeaShooter", 3 },
	{ "ZombieNormalPeaShooterSingle", "ZombieNormal", "", "PeaShooterSingle", 3 },
	{ "ZombieNormalPresentBox", "ZombieNormal", "", "PresentBox", 3 },
	{ "ZombieNormalScreendoor", "ZombieNormal", "screendoor", "", 2 },
	{ "ZombieNormalSnowPea", "ZombieNormal", "", "SnowPea", 3 },
	{ "ZombieNormalSquash", "ZombieNormal", "", "Squash", 3 },
	{ "ZombieNormalStarfruit", "ZombieNormal", "", "Starfruit", 3 },
	{ "ZombieNormalSunflower", "ZombieNormal", "", "SunFlower", 3 },
	{ "ZombieNormalTallnut", "ZombieNormal", "", "Tallnut", 3 },
	{ "ZombieNormalThreePeater", "ZombieNormal", "", "ThreePeater", 3 },
	{ "ZombieNormalWallnut", "ZombieNormal", "", "Wallnut", 3 },
	{ "ZombieNormalWallnutABC", "ZombieNormal", "", "WallnutABC", 3 },
	{ "ZombieNormalWildPea", "ZombieNormal", "", "WildPea", 3 },
	{ "ZombieNormalWinterMelon", "ZombieNormal", "", "WinterMelon", 3 },
	{ "ZombiePaper", "ZombiePaper", "", "", 1 },
	{ "ZombiePaperYeti", "ZombiePaperYeti", "", "", 1 },
	{ "ZombiePaperball", "ZombiePaperball", "", "", 1 },
	{ "ZombiePogo", "ZombiePogo", "", "", 1 },
	{ "ZombiePogoDancer", "ZombiePogoDancer", "", "", 1 },
	{ "ZombiePogoJackson", "ZombiePogoJackson", "", "", 1 },
	{ "ZombiePogoball", "ZombiePogoball", "", "", 1 },
	{ "ZombiePolestriker", "ZombiePolestriker", "", "", 1 },
	{ "ZombiePolevaulter", "ZombiePolevaulter", "", "", 1 },
	{ "ZombiePolevaulterHelmet", "ZombiePolevaulter", "", "", 4 },
	{ "ZombiePortal", "ZombiePortal", "", "", 1 },
	{ "ZombiePot", "ZombiePot", "", "", 1 },
	{ "ZombieQX", "ZombieQX", "", "", 1 },
	{ "ZombieRaker", "ZombieRaker", "", "", 1 },
	{ "ZombieRakerWallnut", "ZombieRaker", "", "Wallnut", 3 },
	{ "ZombieRobot", "ZombieRobot", "", "", 1 },
	{ "ZombieSeaDemon", "ZombieSeaDemon", "", "", 1 },
	{ "ZombieShadow", "ZombieShadow", "", "", 1 },
	{ "ZombieShadowBlack", "ZombieShadowBlack", "", "", 1 },
	{ "ZombieShadowBucket", "ZombieShadow", "", "", 4 },
	{ "ZombieShadowCone", "ZombieShadow", "", "", 4 },
	{ "ZombieShark", "ZombieShark", "", "", 1 },
	{ "ZombieShieldArmor", "ZombieShieldArmor", "", "", 1 },
	{ "ZombieSiren", "ZombieSiren", "", "", 1 },
	{ "ZombieSkeleton", "ZombieSkeleton", "", "", 1 },
	{ "ZombieSkeletuar", "ZombieSkeletuar", "", "", 1 },
	{ "ZombieSleepMage", "ZombieSleepMage", "", "", 1 },
	{ "ZombieSleeper", "ZombieSleeper", "", "", 1 },
	{ "ZombieSnailShell", "ZombieSnailShell", "", "", 1 },
	{ "ZombieSnorkle", "ZombieSnorkle", "", "", 1 },
	{ "ZombieSnorkleDoomTanglekelp", "ZombieSnorkle", "", "DoomTanglekelp", 3 },
	{ "ZombieSnorkleTanglekelp", "ZombieSnorkle", "", "Tanglekelp", 3 },
	{ "ZombieSoccer", "ZombieSoccer", "", "", 1 },
	{ "ZombieSwanRider", "ZombieSwanRider", "", "", 1 },
	{ "ZombieTarget", "ZombieTarget", "", "", 1 },
	{ "ZombieTimeMage", "ZombieTimeMage", "", "", 1 },
	{ "ZombieUfo", "ZombieUfo", "", "", 1 },
	{ "ZombieVampire", "ZombieVampire", "", "", 1 },
	{ "ZombieWitch", "ZombieWitch", "", "", 1 },
	{ "ZombieWorker", "ZombieWorker", "", "", 1 },
	{ "ZombieYetiBobsledTeam", "ZombieYetiBobsledTeam", "", "", 1 },
	{ "ZombieYetiDigger", "ZombieYetiDigger", "", "", 1 },
	{ "ZombieYetiFootball", "ZombieYetiFootball", "", "", 1 },
	{ "ZombieZamboni", "ZombieZamboni", "", "", 1 },
	{ "ZombieZamboniGatlingPea", "ZombieZamboni", "", "GatlingPea", 3 },
	{ "ZombieZamboniIceShroom", "ZombieZamboni", "", "IceShroom", 3 },
	{ "ZombieZambonipult", "ZombieZambonipult", "", "", 1 },
};

#define TD_PACKET_COUNT ((int)(sizeof(TD_PACKET_DEFS)/sizeof(TD_PACKET_DEFS[0])))

/* 返回该僵尸的 packet 定义；表里没有则返回 NULL。 */
static inline const TowerDefensePacketDef *td_packet_of(const char *name)
{
	int i;
	if (!name) return 0;
	for (i = 0; i < TD_PACKET_COUNT; i++)
		if (strcmp(TD_PACKET_DEFS[i].variant, name) == 0) return &TD_PACKET_DEFS[i];
	return 0;
}

#endif /* TD_PACKET_H */
