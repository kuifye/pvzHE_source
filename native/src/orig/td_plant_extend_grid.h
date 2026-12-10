/* 自动生成，勿手改 —— tools/gen_plant_extend_grid.py
 *
 * 来源：pck 内 .godot/exported/gameplay/Asset/Anime/Character/Plant/
 *       <植物目录>/Config/TowerDefensePlant*.res 的 TowerDefensePlantConfig.extendGrid。
 * 语义：植物除自身所占的格以外，还要占据这些相对格（col+dc, row+dr）。
 *       [[1,0]] = 同时占右邻一格，即「玉米加农炮 / 热狗射手」这类两格植物。
 *
 * 逆向口径（原作 TowerDefenseCellInstance.CanPacketPlant 检查 extendGrid）：
 *   · 种下时右邻格必须可种且为空；
 *   · 右邻格此后被这株植物占住，不能再种任何东西；
 *   · 僵尸踩进右邻格时啃的是这株植物本体；铲子点右邻格也铲掉本体。
 * 移植版不建「影子植物」实体，改由 battle_geometry.h 的 grid_* helper
 * 动态解析，避免影子被渲染/更新/索敌当成第二株植物。
 *
 * 扫描 Config 下的 .res 共 669 个，命中多格植物 9 株。
 */
#ifndef TD_PLANT_EXTEND_GRID_H
#define TD_PLANT_EXTEND_GRID_H

typedef struct {
	const char *name;  /* TD_PLANTS[].saveName */
	int dc, dr;        /* 相对自身格的偏移 */
} TowerDefenseExtendGridRow;

static const TowerDefenseExtendGridRow TD_PLANT_EXTEND_GRID[] = {
	{ "PlantCobCannon", 1, 0 },
	{ "PlantDoomCobCannon", 1, 0 },
	{ "PlantGarCobCannon", 1, 0 },
	{ "PlantHotDog", 1, 0 },
	{ "PlantIceCobCannon", 1, 0 },
	{ "PlantPeaCannon", 1, 0 },
	{ "PlantPumpSled", 1, 0 },
	{ "PlantPumpkinBig", 1, 0 },
	{ "PlantRobot", 1, 0 },
};
#define TD_PLANT_EXTEND_GRID_COUNT \
	((int)(sizeof(TD_PLANT_EXTEND_GRID) / sizeof(TD_PLANT_EXTEND_GRID[0])))

#endif /* TD_PLANT_EXTEND_GRID_H */
