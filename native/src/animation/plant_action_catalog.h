/* Generated candidate profiles: source FPS; component time scales pending. */
    {"PlantButterGloomShroom", "plants_anim/ButterGloomShroom/Attack.png", PLANT_VISUAL_ATTACK, 28, 8, 12.000000f},
    {"PlantButterGloomShroom", "plants_anim/ButterGloomShroom/Attack.png", PLANT_VISUAL_FIRE, 28, 8, 12.000000f},
    {"PlantCatFlower", "plants_anim/CatFlower/Fire.png", PLANT_VISUAL_FIRE, 25, 12, 12.000000f},
    {"PlantCatPot", "plants_anim/CatPot/Fire.png", PLANT_VISUAL_FIRE, 16, 10, 12.000000f},
    {"PlantCornpultM", "plants_anim/CornpultM/Fire.png", PLANT_VISUAL_FIRE, 34, 10, 12.000000f},
    {"PlantCorntrop", "plants_anim/Corntrop/Attack.png", PLANT_VISUAL_ATTACK, 10, 3, 24.000000f},
    {"PlantCorntrop", "plants_anim/Corntrop/Attack.png", PLANT_VISUAL_FIRE, 10, 3, 24.000000f},
    {"PlantDoomCobCannon", "plants_anim/DoomCobCannon/Fire.png", PLANT_VISUAL_FIRE, 42, 24, 12.000000f},
    {"PlantFeverStar", "plants_anim/FeverStar/Fire.png", PLANT_VISUAL_FIRE, 17, 11, 12.000000f},
    {"PlantFumeShroom", "plants_anim/FumeShroom/Fire.png", PLANT_VISUAL_FIRE, 30, 10, 12.000000f},
    {"PlantFumeShroomC", "plants_anim/FumeShroomC/Fire.png", PLANT_VISUAL_FIRE, 30, 10, 12.000000f},
    {"PlantGloomShroom", "plants_anim/GloomShroom/Attack.png", PLANT_VISUAL_ATTACK, 28, 8, 12.000000f},
    {"PlantGloomShroom", "plants_anim/GloomShroom/Attack.png", PLANT_VISUAL_FIRE, 28, 8, 12.000000f},
    {"PlantGloomSquash", "plants_anim/GloomSquash/Attack.png", PLANT_VISUAL_ATTACK, 28, 7, 12.000000f},
    {"PlantGloomSquash", "plants_anim/GloomSquash/Attack.png", PLANT_VISUAL_FIRE, 28, 7, 12.000000f},
    {"PlantGoldMelonpult", "plants_anim/GoldMelonpult/Fire.png", PLANT_VISUAL_FIRE, 38, 13, 12.000000f},
    {"PlantHypnoShroomShooter", "plants_anim/HypnoShroomShooter/Fire.png", PLANT_VISUAL_FIRE, 19, 10, 12.000000f},
    {"PlantIceCactus", "plants_anim/IceCactus/Fire.png", PLANT_VISUAL_FIRE, 15, 8, 12.000000f},
    /* v158 长高版开火：原作 IceCactus.res clips UpFire=[70,84]（15 帧），
     * fire 事件在 78 → 相对 index 8。 */
    {"PlantIceCactus", "plants_anim/IceCactus/UpFire.png", PLANT_VISUAL_FIRE_UP, 15, 8, 12.000000f},
    {"PlantIceCobCannon", "plants_anim/IceCobCannon/Fire.png", PLANT_VISUAL_FIRE, 42, 23, 12.000000f},
    {"PlantIceSeaShroom", "plants_anim/IceSeaShroom/Fire.png", PLANT_VISUAL_FIRE, 14, 8, 12.000000f},
    {"PlantIcenut", "plants_anim/Icenut/Fire.png", PLANT_VISUAL_FIRE, 14, 7, 12.000000f},
    {"PlantJalapult", "plants_anim/Jalapult/Fire.png", PLANT_VISUAL_FIRE, 38, 10, 12.000000f},
    {"PlantKabbageTail", "plants_anim/KabbageTail/Fire.png", PLANT_VISUAL_FIRE, 16, 10, 12.000000f},
    {"PlantMelonnut", "plants_anim/Melonnut/Fire.png", PLANT_VISUAL_FIRE, 21, 1, 12.000000f},
    {"PlantMelonpultSpike", "plants_anim/MelonpultSpike/Fire.png", PLANT_VISUAL_FIRE, 38, 11, 12.000000f},
    {"PlantNutpult", "plants_anim/Nutpult/Fire.png", PLANT_VISUAL_FIRE, 38, 11, 12.000000f},
    {"PlantPeaCannon", "plants_anim/PeaCannon/Fire.png", PLANT_VISUAL_FIRE, 42, 24, 12.000000f},
    {"PlantPeaCat", "plants_anim/PeaCat/Fire.png", PLANT_VISUAL_FIRE, 25, 10, 12.000000f},
    {"PlantPeaLilyPad", "plants_anim/PeaLilyPad/Fire.png", PLANT_VISUAL_FIRE, 10, 5, 12.000000f},
    {"PlantPeaPot", "plants_anim/PeaPot/Fire.png", PLANT_VISUAL_FIRE, 25, 12, 12.000000f},
    {"PlantPotSpike", "plants_anim/PotSpike/Attack.png", PLANT_VISUAL_ATTACK, 10, 6, 12.000000f},
    {"PlantPotSpike", "plants_anim/PotSpike/Attack.png", PLANT_VISUAL_FIRE, 10, 6, 12.000000f},
    {"PlantPowShroom", "plants_anim/PowShroom/Fire.png", PLANT_VISUAL_FIRE, 30, 10, 12.000000f},
    {"PlantPuffPot", "plants_anim/PuffPot/Fire.png", PLANT_VISUAL_FIRE, 13, 9, 12.000000f},
    {"PlantPumpkinCannon", "plants_anim/PumpkinCannon/Fire.png", PLANT_VISUAL_FIRE, 42, 24, 12.000000f},
    /* v310 巫师南瓜：20s 一轮的三连变形魔法（组件直触发，只有 FIRE 一条）。
     * 源 res 的 Attack=[21,41]（21 帧 @12fps），'attack' 事件在源帧 32
     * （相对 index 11）。这里 event 记 **0** 而不是 11：本引擎的弹在触发瞬间
     * 就出去，不等动画；而 prepare(…,0.0f) 把起始 elapsed 定在 event/fps ——
     * 记 11 就等于「从抬手那一拍才开始演」，前 0.917s 的起手被吞掉，画面是
     * 整株突然跳成施法姿势再滑回去。记 0 = 从第 0 帧演完整段 1.75s。
     * 页几何：156x124（Idle 是 134x124），页高与 Idle 相同、左右对称各留
     * 11px 透明边，所以绘制侧 scale/cx/top 三个补偿一个都不需要，
     * 见 tools/rebake_pumpkin_wizard_attack.py。 */
    {"PlantPumpkinWizard", "plants_anim/PumpkinWizard/Attack.png", PLANT_VISUAL_FIRE, 21, 0, 12.000000f},
    {"PlantScaredySunShroom", "plants_anim/ScaredySunShroom/Fire.png", PLANT_VISUAL_FIRE, 15, 7, 12.000000f},
    {"PlantSeaNut", "plants_anim/SeaNut/Fire.png", PLANT_VISUAL_FIRE, 14, 8, 12.000000f},
    {"PlantSeaStar", "plants_anim/SeaStar/Fire.png", PLANT_VISUAL_FIRE, 17, 10, 12.000000f},
    {"PlantSnowCornpult", "plants_anim/SnowCornpult/Fire.png", PLANT_VISUAL_FIRE, 34, 11, 12.000000f},
    {"PlantSnowPeaCat", "plants_anim/SnowPeaCat/Fire.png", PLANT_VISUAL_FIRE, 25, 10, 12.000000f},
    {"PlantSpikeShroom", "plants_anim/SpikeShroom/Fire.png", PLANT_VISUAL_FIRE, 29, 11, 36.000000f},
    {"PlantSquidGloomShroom", "plants_anim/SquidGloomShroom/Attack.png", PLANT_VISUAL_ATTACK, 28, 9, 12.000000f},
    {"PlantSquidGloomShroom", "plants_anim/SquidGloomShroom/Attack.png", PLANT_VISUAL_FIRE, 28, 9, 12.000000f},
    {"PlantSunCactus", "plants_anim/SunCactus/Fire.png", PLANT_VISUAL_FIRE, 15, 8, 12.000000f},
    /* v158 长高版开火：SunCactus.res clips UpFire=[70,84]（15 帧），
     * fire 事件在 78 → 相对 index 8。 */
    {"PlantSunCactus", "plants_anim/SunCactus/UpFire.png", PLANT_VISUAL_FIRE_UP, 15, 8, 12.000000f},
    {"PlantSunpult", "plants_anim/Sunpult/Fire.png", PLANT_VISUAL_FIRE, 17, 10, 12.000000f},
    {"PlantTwinKabbage", "plants_anim/TwinKabbage/Fire.png", PLANT_VISUAL_FIRE, 16, 11, 12.000000f},
    {"PlantWinterMelonCat", "plants_anim/WinterMelonCat/Fire.png", PLANT_VISUAL_FIRE, 31, 9, 12.000000f},
    {"PlantWinterMelonShroom", "plants_anim/WinterMelonShroom/Fire.png", PLANT_VISUAL_FIRE, 30, 10, 12.000000f},
    {"PlantWinterMelonX", "plants_anim/WinterMelonX/Fire.png", PLANT_VISUAL_FIRE, 38, 11, 12.000000f},
/* v89 原版植物增量 */
    {"PlantCabbageCobX", "plants_anim/CabbageCobX/Fire.png", PLANT_VISUAL_FIRE, 38, 11, 12.000000f},
    {"PlantCabbagepult", "plants_anim/Cabbagepult/Fire.png", PLANT_VISUAL_FIRE, 38, 10, 12.000000f},
    {"PlantCactus", "plants_anim/Cactus/Fire.png", PLANT_VISUAL_FIRE, 18, 10, 12.000000f},
    /* v158：UpFire 原本也写成 PLANT_VISUAL_FIRE，与上一行同 kind，
     * plant_visual_profile() 线性扫描只会返回第一条 Fire.png，
     * 这条贴图（伸长后的仙人掌）从来没被用过。改成长高专用 kind。 */
    {"PlantCactus", "plants_anim/Cactus/UpFire.png", PLANT_VISUAL_FIRE_UP, 14, 6, 12.000000f},
    {"PlantCaltrop", "plants_anim/Caltrop/Attack.png", PLANT_VISUAL_ATTACK, 10, 3, 12.000000f},
    {"PlantCatTail", "plants_anim/CatTail/Fire.png", PLANT_VISUAL_FIRE, 16, 9, 12.000000f},
    {"PlantChomper", "plants_anim/Chomper/Bite.png", PLANT_VISUAL_ATTACK, 25, 16, 12.000000f},
    /* v193c 三叶大嘴花：pck 的 clips 是 Idle/BiteStart/BiteLoop/BiteEnd/Chew/
     * Swallow 六段，事件只有两个：BiteEnd 第 2 帧 `attack`、Swallow 第 15 帧
     * `blow`。移植版的大嘴花模型是「单动作 + 单事件」，所以把
     * BiteStart(14)+BiteLoop(6)+BiteEnd(11) 拼成一条 31 帧的 BiteChain 当
     * Attack，attack 落在第 22 帧；Swallow 另立 SWALLOW 动作，咀嚼 30 秒
     * 结束后才播（见 battle_plants.c 的 chomper 分支）。
     * v193 曾直接把 Swallow 当 Attack：一上来就播「吞咽」，没有咬合动作。 */
    {"PlantChomperBlow", "plants_anim/ChomperBlow/BiteChain.png", PLANT_VISUAL_ATTACK, 31, 22, 12.000000f},
    {"PlantChomperBlow", "plants_anim/ChomperBlow/Swallow.png", PLANT_VISUAL_SWALLOW, 28, 15, 12.000000f},
    {"PlantCobCannon", "plants_anim/CobCannon/Fire.png", PLANT_VISUAL_FIRE, 42, 24, 12.000000f},
    {"PlantCornRotater", "plants_anim/CornRotater/Fire.png", PLANT_VISUAL_FIRE, 16, 10, 12.000000f},
    {"PlantCornpult", "plants_anim/Cornpult/Fire.png", PLANT_VISUAL_FIRE, 34, 10, 12.000000f},
    {"PlantGatlingPeaZ", "plants_anim/GatlingPeaZ/Fire.png", PLANT_VISUAL_FIRE, 39, 10, 12.000000f},
    {"PlantGatlingPot", "plants_anim/GatlingPot/Fire.png", PLANT_VISUAL_FIRE, 39, 12, 12.000000f},
    {"PlantMelonpult", "plants_anim/Melonpult/Fire.png", PLANT_VISUAL_FIRE, 38, 11, 12.000000f},
    {"PlantPopcornpult", "plants_anim/Popcornpult/Fire.png", PLANT_VISUAL_FIRE, 34, 12, 12.000000f},
    {"PlantPuffShroom", "plants_anim/PuffShroom/Fire.png", PLANT_VISUAL_FIRE, 13, 9, 12.000000f},
    {"PlantScaredyShroom", "plants_anim/ScaredyShroom/Fire.png", PLANT_VISUAL_FIRE, 15, 7, 12.000000f},
    {"PlantSeaShroom", "plants_anim/SeaShroom/Fire.png", PLANT_VISUAL_FIRE, 14, 7, 12.000000f},
    {"PlantSpikeRock", "plants_anim/SpikeRock/Attack.png", PLANT_VISUAL_ATTACK, 15, 9, 12.000000f},
    {"PlantStarfruit", "plants_anim/Starfruit/Fire.png", PLANT_VISUAL_FIRE, 17, 9, 12.000000f},
    {"PlantWinterMelon", "plants_anim/WinterMelon/Fire.png", PLANT_VISUAL_FIRE, 38, 11, 12.000000f},
    {"PlantGatlingPea", "plants_anim/GatlingPea/Fire.png", PLANT_VISUAL_FIRE, 39, 10, 12.000000f},
    {"PlantPeaShooter", "plants_anim/PeaShooter/Fire.png", PLANT_VISUAL_FIRE, 25, 12, 12.000000f},
    {"PlantSnowPea", "plants_anim/SnowPea/Fire.png", PLANT_VISUAL_FIRE, 25, 12, 12.000000f},
    {"PlantThreeCactus", "plants_anim/ThreeCactus/Fire.png", PLANT_VISUAL_FIRE, 36, 20, 12.000000f},
    {"PlantCherryBomb", "plants_anim/CherryBomb/Explode.png", PLANT_VISUAL_EXPLODE, 14, 14, 12.000000f},
    {"PlantJalapeno", "plants_anim/Jalapeno/Explode.png", PLANT_VISUAL_EXPLODE, 13, 13, 15.000000f},
    {"PlantDoomShroom", "plants_anim/DoomShroom/Explode.png", PLANT_VISUAL_EXPLODE, 33, 33, 36.000000f},
    {"PlantDoomShroomF", "plants_anim/DoomShroomF/Explode.png", PLANT_VISUAL_EXPLODE, 32, 32, 36.000000f},
    {"PlantHypnoDoomShroom", "plants_anim/HypnoDoomShroom/Explode.png", PLANT_VISUAL_EXPLODE, 33, 33, 36.000000f},
    {"PlantTabooDoomShroom", "plants_anim/TabooDoomShroom/Explode.png", PLANT_VISUAL_EXPLODE, 22, 22, 24.000000f},
    {"PlantJalaCherryBomb", "plants_anim/JalaCherryBomb/Explode.png", PLANT_VISUAL_EXPLODE, 14, 14, 12.000000f},
    {"PlantGarlicJalapeno", "plants_anim/GarlicJalapeno/Explode.png", PLANT_VISUAL_EXPLODE, 13, 13, 12.000000f},
    {"PlantSunBomb", "plants_anim/SunBomb/Explode.png", PLANT_VISUAL_EXPLODE, 17, 17, 12.000000f},
    {"PlantDoomShroomGar", "plants_anim/DoomShroomGar/Explode.png", PLANT_VISUAL_EXPLODE, 34, 34, 36.000000f},
    /* v123 多节点：源 fps 12 x 组件 timeScale，已手工折算进 fps（同 ThreePeater 口径） */
    {"PlantCatGatlingPea", "plants_anim/CatGatlingPea/Fire.png", PLANT_VISUAL_FIRE, 39, 10, 36.000000f},
    {"PlantPeaShooterMagic", "plants_anim/PeaShooterMagic/Fire.png", PLANT_VISUAL_FIRE, 25, 12, 24.000000f},
    {"PlantPumpkinPea", "plants_anim/PumpkinPea/Fire.png", PLANT_VISUAL_FIRE, 25, 9, 24.000000f},
    {"PlantPumpkinPult", "plants_anim/PumpkinPult/Fire.png", PLANT_VISUAL_FIRE, 38, 13, 36.000000f},
    {"PlantCabbageCob", "plants_anim/CabbageCob/Fire.png", PLANT_VISUAL_FIRE, 38, 11, 36.000000f},
    {"PlantCabbagepultInside", "plants_anim/CabbagepultInside/Fire.png", PLANT_VISUAL_FIRE, 38, 12, 24.000000f},
    {"PlantCatTailZ", "plants_anim/CatTailZ/Fire.png", PLANT_VISUAL_FIRE, 16, 9, 36.000000f},
    {"PlantCattailMagic", "plants_anim/CattailMagic/Fire.png", PLANT_VISUAL_FIRE, 16, 10, 36.000000f},
    {"PlantDiamondseed", "plants_anim/Diamondseed/Fire.png", PLANT_VISUAL_FIRE, 22, 9, 36.000000f},
    {"PlantFumeSeaShroom", "plants_anim/FumeSeaShroom/Fire.png", PLANT_VISUAL_FIRE, 30, 10, 12.000000f},
    {"PlantFumeShroomMagic", "plants_anim/FumeShroomMagic/Fire.png", PLANT_VISUAL_FIRE, 30, 10, 12.000000f},
    {"PlantGWC", "plants_anim/GWC/Fire.png", PLANT_VISUAL_FIRE, 16, 10, 24.000000f},
    {"PlantGarCobCannon", "plants_anim/GarCobCannon/Fire.png", PLANT_VISUAL_FIRE, 42, 24, 11.000000f},
    {"PlantGatlingCabbage", "plants_anim/GatlingCabbage/Fire.png", PLANT_VISUAL_FIRE, 38, 12, 36.000000f},
    {"PlantGoldCat", "plants_anim/GoldCat/Fire.png", PLANT_VISUAL_FIRE, 16, 10, 36.000000f},
    {"PlantGoldPea", "plants_anim/GoldPea/Fire.png", PLANT_VISUAL_FIRE, 17, 9, 36.000000f},
    {"PlantHWC", "plants_anim/HWC/Fire.png", PLANT_VISUAL_FIRE, 19, 10, 24.000000f},
    {"PlantPeaVase", "plants_anim/PeaVase/Fire.png", PLANT_VISUAL_FIRE, 25, 12, 36.000000f},
    {"PlantPeashooterZ", "plants_anim/PeashooterZ/Fire.png", PLANT_VISUAL_FIRE, 25, 12, 36.000000f},
    {"PlantPotatoCobCannon", "plants_anim/PotatoCobCannon/Fire.png", PLANT_VISUAL_FIRE, 42, 24, 12.000000f},
    {"PlantPotatoStar", "plants_anim/PotatoStar/Fire.png", PLANT_VISUAL_FIRE, 17, 10, 36.000000f},
    {"PlantSWC", "plants_anim/SWC/Fire.png", PLANT_VISUAL_FIRE, 38, 12, 24.000000f},
    {"PlantScaredyShroomElf", "plants_anim/ScaredyShroomElf/Fire.png", PLANT_VISUAL_FIRE, 15, 8, 36.000000f},
    /* v314：精灵胆小菇「受惊 -> 蜷成一团 -> 化孢子」。13 帧 @ 源帧率 12
     * = 1.083s，与普通胆小菇的 Scared 同长；event 记 0 —— 孢子不在剪辑中途
     * 打，而是**播完**才打（原作 AnimeCompleted("Scared") -> Vanish(true)），
     * 由 battle_plants.c 的 plant_update_elf 判定，与 prepare 的事件时刻无关。 */
    {"PlantScaredyShroomElf", "plants_anim/ScaredyShroomElf/Scared.png", PLANT_VISUAL_SCARED, 13, 0, 12.000000f},
    /* v314：精灵小喷菇消散，15 帧 @12fps = 1.25s。同上，event=0。 */
    {"PlantPuffShroomElf", "plants_anim/PuffShroomElf/Fade.png", PLANT_VISUAL_FADE, 15, 0, 12.000000f},
    {"PlantSeaShroomMagic", "plants_anim/SeaShroomMagic/Fire.png", PLANT_VISUAL_FIRE, 14, 7, 24.000000f},
    {"PlantSealeaf", "plants_anim/Sealeaf/Fire.png", PLANT_VISUAL_FIRE, 14, 7, 24.000000f},
    {"PlantSnowManPea", "plants_anim/SnowManPea/Fire.png", PLANT_VISUAL_FIRE, 25, 12, 24.000000f},
    {"PlantSplitPeaCat", "plants_anim/SplitPeaCat/Fire.png", PLANT_VISUAL_FIRE, 25, 10, 36.000000f},
    {"PlantStarCaltrop", "plants_anim/StarCaltrop/Fire.png", PLANT_VISUAL_FIRE, 17, 10, 12.000000f},
    {"PlantStarRobot", "plants_anim/StarRobot/Fire.png", PLANT_VISUAL_FIRE, 17, 10, 12.000000f},
    {"PlantTallnutSurf", "plants_anim/TallnutSurf/Fire.png", PLANT_VISUAL_FIRE, 17, 9, 12.000000f},
    {"PlantThreeCornpult", "plants_anim/ThreeCornpult/Fire.png", PLANT_VISUAL_FIRE, 34, 11, 36.000000f},
