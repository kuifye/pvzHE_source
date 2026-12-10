#ifndef ZOMBIE_DIGGER_EXTRA_H
#define ZOMBIE_DIGGER_EXTRA_H
/* Digger source clips: 12 fps; Drill is played at 2x by its state. */
static const struct ZSClip DIGGER_EXTRA_CLIPS[] = {
    { "zombies/ZombieDigger/ZombieDigger_Dig.png", 18, 1, 12.0, -1 },
    { "zombies/ZombieDigger/ZombieDigger_Drill.png", 18, 0, 12.0, -1 },
    { "zombies/ZombieDigger/ZombieDigger_Land.png", 15, 0, 12.0, -1 },
    { "zombies/ZombieDigger/ZombieDigger_Dizzy.png", 21, 0, 12.0, -1 },
    { "zombies/ZombieDiggerGatlingPea/ZombieDiggerGatlingPea_Dig.png", 18, 1, 12.0, -1 },
    { "zombies/ZombieDiggerGatlingPea/ZombieDiggerGatlingPea_Drill.png", 18, 0, 12.0, -1 },
    { "zombies/ZombieDiggerGatlingPea/ZombieDiggerGatlingPea_Land.png", 15, 0, 12.0, -1 },
    { "zombies/ZombieDiggerGatlingPea/ZombieDiggerGatlingPea_Dizzy.png", 21, 0, 12.0, -1 },
    { "zombies/ZombieDiggerPotatoMine/ZombieDiggerPotatoMine_Dig.png", 18, 1, 12.0, -1 },
    { "zombies/ZombieDiggerPotatoMine/ZombieDiggerPotatoMine_Drill.png", 18, 0, 12.0, -1 },
    { "zombies/ZombieDiggerPotatoMine/ZombieDiggerPotatoMine_Land.png", 15, 0, 12.0, -1 },
    { "zombies/ZombieDiggerPotatoMine/ZombieDiggerPotatoMine_Dizzy.png", 21, 0, 12.0, -1 },
    /* v76 雪人矿工（ZombieYetiDigger）：pck 里它只有 Walk/Eat/Death 三张条，
     * Dig/Drill/Land/Vertigo 四段是共用 ZombieDigger 的「拿镐子挖地」动作
     * （原作 TowerDefenseZombieYetiDigger.DigEntered() 同样是
     *  sprite.SetAnimation("Dig")，镐子由 ArmorPick 图层提供，出土时
     *  ArmorDelete("Pick") 卸掉）。所以这里直接指向矿工的 four clips，
     *  不要再让状态 17..20 落到空 clip 上变成「缺失贴图」。 */
    { "zombies/ZombieDigger/ZombieDigger_Dig.png", 18, 1, 12.0, -1 },
    { "zombies/ZombieDigger/ZombieDigger_Drill.png", 18, 0, 12.0, -1 },
    { "zombies/ZombieDigger/ZombieDigger_Land.png", 15, 0, 12.0, -1 },
    { "zombies/ZombieDigger/ZombieDigger_Dizzy.png", 21, 0, 12.0, -1 },
};
#endif
