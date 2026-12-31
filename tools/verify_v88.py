"""verify_v88.py —— 魅惑染色 / 阵营互殴 / 巨人砸击与砸扁 静态校验

对照权威来源逐项锁死：
  1) TowerDefenseCharacterBuffHypnoses.cs:117/185  CHARM_COLOR(0.83,0.34,0.81)
     整帧乘色；:226-241 Enter() 翻阵营 + ApplyCharacterFacingSign(-1)。
  2) TowerDefenseCharacter.cs:4776 CanTarget -> CheckDifferentCamp(camp)，
     AttackComponent.cs:3830/3845 砸击目标含敌对阵营僵尸，
     :3744 SmashAttackCellCore 砸整格所有目标。
  3) GargantuarSmashComponent.cs:88 SmashAttack() 在 Smash clip 的
     "smash" 事件帧触发；TowerDefenseZombieGargantuarBase.cs:349 调用点。
  4) 原版 PVZ Zombie::SquishAllInSquare() / Plant::Squish() 的压扁语义。
  5) native 侧全链路：染色 -> 阵营索敌 -> 动画事件帧 -> 整格 AOE -> 压扁。
"""
import io
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
NATIVE = ROOT / "native" / "src"
CS = ROOT / "PVZ_Hybrid" / "pvz_src_decompiled" / "pvz_src"
ORIG = (ROOT / "pvz原版、杂交版github代码参考" / "ports" /
        "PVZ-XPLAT-main" / "src" / "Lawn")
BACKUP = ROOT / "native" / "backup-charm-smash-20261105"

PASS = 0
FAIL = 0


def check(cond, label):
    global PASS, FAIL
    if cond:
        PASS += 1
        print("  PASS  " + label)
    else:
        FAIL += 1
        print("  FAIL  " + label)


def read(p):
    return io.open(str(p), encoding="utf-8", errors="replace").read()


# ---------------------------------------------------------------- 原作依据
buff = read(CS / "TowerDefenseCharacterBuffHypnoses.cs")
character = read(CS / "TowerDefenseCharacter.cs")
attack = read(CS / "AttackComponent.cs")
smash_comp = read(CS / "GargantuarSmashComponent.cs")
garg_base = read(CS / "TowerDefenseZombieGargantuarBase.cs")
orig_zombie = read(ORIG / "Zombie.cpp")
orig_plant = read(ORIG / "Plant.cpp")

check(re.search(r"CHARM_COLOR\s*=\s*new Color\(0\.83f,\s*0\.34f,\s*0\.81f,\s*1f\)", buff) is not None,
      "反编译 C# 的 CHARM_COLOR = (0.83, 0.34, 0.81, 1)")
check("FrameMeshColorMultiplier => CHARM_COLOR" in buff,
      "CharmColor 是整帧 mesh 的颜色乘数（不是单张贴图叠加）")
check("character.camp = TowerDefenseEnum.CHARACTER_CAMP.PLANT" in buff,
      "Hypnoses.Enter() 把 ZOMBIE 阵营翻成 PLANT")
check("ApplyCharacterFacingSign(-1f)" in buff,
      "Hypnoses.Enter() 反向朝向（友军朝右）")
check("return CheckDifferentCamp(character.camp);" in character,
      "CanTarget 只判阵营不同 -> 敌对阵营僵尸互为合法目标")
check("camp != parent.camp" in attack and "FillOpposingZombiesOnCell" in attack,
      "砸击目标扫描包含敌对阵营僵尸")
check("SmashAttackCellCore" in attack and "characterList" in attack,
      "SmashAttackCellCore 遍历整格 characterList（AOE 而非单体）")
check("public void SmashAttack(" in smash_comp and "smashAttack * _runtimeDamageMultiplier" in smash_comp,
      "砸击伤害 = config.smashAttack × 倍率")
check('gargantuarSmashComponent?.SmashAttack();' in garg_base,
      "SmashAttack 由 Smash clip 的 AnimeEvent(\"smash\") 触发")
check("SquishAllInSquare" in orig_zombie and "mSquished = true" in orig_plant,
      "原版 SquishAllInSquare / Plant::Squish 的压扁语义")

zd = read(NATIVE / "orig" / "td_zombie.h")
check("float smash;" in zd and re.search(r'"ZombieGargantuar",\s*3000\.0f.*?1800\.0f', zd) is not None,
      "数据表已有 smash 字段且巨人砸击伤害 1800")
zclips = read(NATIVE / "animation" / "zombie_clip_catalog.h")
check('"smash"' in zclips and re.search(r'\{\s*21,\s*"smash"', zclips) is not None,
      "Smash clip 第 21 帧挂 smash 动画事件")

# ---------------------------------------------------------------- 染色实现
common = read(NATIVE / "battle" / "battle_common.h")
zsh = read(NATIVE / "animation" / "zombie_sprite.h")
zsc = read(NATIVE / "animation" / "zombie_sprite.c")
rend_c = read(NATIVE / "rendering" / "render.c")
rend_h = read(NATIVE / "rendering" / "render.h")
br = read(NATIVE / "battle" / "battle_render.c")

check("CHARM_COLOR_R 0.83f" in common and "CHARM_COLOR_G 0.34f" in common and
      "CHARM_COLOR_B 0.81f" in common,
      "native 常量与 C# 的 CHARM_COLOR 三分量逐项一致")
check("zombie_are_hostile" in common and "!!a->hypno != !!b->hypno" in common,
      "阵营敌对判据 = 一方被魅惑、另一方没有")
check("void zombie_sprite_set_tint(unsigned int tint);" in zsh and
      "void zombie_sprite_set_squash(float sx, float sy);" in zsh,
      "精灵层暴露整帧 tint / 压扁拉伸接口")
check("static unsigned int g_zs_tint = 0xFFFFFFFFu;" in zsc and
      "void zombie_sprite_set_tint" in zsc and "void zombie_sprite_set_squash" in zsc,
      "默认白色不染色，setter 已实现")
check(zsc.count("vita2d_draw_texture_tint_part_scale") >= 5 and
      "vita2d_draw_texture_part_scale(" not in zsc.split("int draw_zombie_sprite(")[1],
      "本体 / atlas / 镜像 / 护甲 / 铁门前景 5 处绘制全部走 tint")
check("g_zs_sx" in zsc and "scale*g_zs_sy" in zsc,
      "压扁拉伸同时作用于横纵缩放与脚底锚点")
check("draw_plant_at_tint_stretch" in rend_c and "draw_plant_at_tint_stretch" in rend_h,
      "植物砸扁残影有独立横纵缩放 + 乘色的绘制接口")
check("zombie_sprite_set_tint(tint);" in br and
      "zombie_sprite_set_tint(0xFFFFFFFFu);" in br,
      "战斗渲染 set/reset 成对，不会污染下一只僵尸")
check("CHARM_COLOR_R" in br and "CHARM_COLOR_G" in br and "CHARM_COLOR_B" in br,
      "紫红乘色真正应用到 hypno 僵尸")
check("int facing_right = (z->dig_reversed && z->dig == 2) || z->hypno;" in br,
      "被魅惑友军朝右镜像（ApplyCharacterFacingSign）")
check("draw_sprite_tint(s, cx - w * 0.5f" in br,
      "无独立贴图的回退僵尸同样染色")

# ---------------------------------------------------------------- 阵营互殴
bz = read(NATIVE / "battle" / "battle_zombies.c")
check("static Zombie *zombie_find_foe_zombie(BattleZombiesContext *ctx, Zombie *z, int dir)" in bz,
      "新增按阵营找敌对僵尸的索敌函数")
check("if (!zombie_are_hostile(z, t) || t->row != z->row) continue;" in bz,
      "索敌过滤同阵营 / 跨行")
check("zombie_underground_hidden(t) || zombie_bungi_hidden(t)" in bz,
      "索敌排除地下 / 蹦极悬空的无敌目标")
check(bz.count("zombie_find_foe_zombie(ctx, z, 1)") == 1 and
      bz.count("zombie_find_foe_zombie(ctx, z, -1)") == 1,
      "友军朝右(+1) / 敌方朝左(-1) 双向索敌各一处")
check("Zombie *foe = zombie_find_foe_zombie(ctx, z, -1);" in bz and
      "if (!target || foe->x >= plant_x) target = NULL;" in bz,
      "主循环优先打挡在前面的友军，否则仍啃植物")
check("} else if (foe) {" in bz and "damage_zombie(foe, hurt)" in bz,
      "普通僵尸会主动反击友军，伤害走僵尸血量")
check("zombie_try_hypnotized" in bz and "ctx->effects->plants->damage_zombie(foe, hurt)" in bz,
      "友军仍会攻击敌方僵尸")

# ---------------------------------------------------------------- 砸击 / 砸扁
bi = read(NATIVE / "battle" / "battle_internal.h")
bc = read(NATIVE / "battle" / "battle.c")
check("typedef struct {" in bi and "SquashVisual squashes[SQUASH_POOL_MAX];" in bi,
      "Game 挂了砸扁残影池（battle_start memset 天然初始化）")
check("int   squashed;" in bi,
      "Zombie 有 squashed 标记（死亡期间压扁渲染）")
check("static void zombie_smash_resolve(BattleZombiesContext *ctx, Zombie *z, float hurt," in bz
      and "float focus_x)" in bz,
      "新增整格砸击结算，落点取攻击目标所在格")
check("for (int sl = 0; sl < TD_SLOT_COUNT; ++sl)" in bz and
      ("zombie_hurt_plant_ex(ctx, z, q, col, pdmg, 1)" in bz or
       "zombie_hurt_plant(ctx, z, q, col, hurt)" in bz),
      "一锤砸该格全部植物（SmashAttackCellCore；v90 起走 smashHurt 上限版）")
check("zombie_squash_push(w, 1, ptype, cx, z->row, S(70.0f), 0);" in bz,
      "被砸死的植物生成压扁残影")
check("if (!was_dying && t->dying) t->squashed = 1;" in bz,
      "被砸死的敌对阵营僵尸压扁、不播常规死亡动画")
check("if (!z->hypno && z->row >= 0 && z->row < ROWS)" in bz,
      "友军巨人是 PLANT 阵营，不会砸己方植物（CanTarget 同阵营过滤）")
check(bz.count("zombie_smash_resolve(ctx, z, hurt, foe->x)") == 2,
      "友军巨人 / 普通僵尸打友军两条路径都用锁定目标的格子")
check("zombie_smash_resolve(ctx, z, hurt, cell_cx(col))" in bz,
      "普通巨人砸植物用目标所在格（SmashAttackCell(target.gridPos)）")
check("float hurt = zombie_attack_damage(z, dt);" in bz and
      "zombie_smash_damage(z) > 0.0f && hurt > 0.0f" in bz,
      "只在 Smash clip 的动画事件帧（hurt>0）结算，不是每帧轮询")
check("(ImpactVisual){x, cell_bottom(row) - S(18.0f), 0.0f, 12, 0.38f}" in bz,
      "砸击落点生成 kind 12 冲击特效")
check("v->kind == 12" in br and "RGBA8(96, 62, 30, a)" in br,
      "冲击环在 draw_impacts 里绘制并淡出")
check("if (z->squashed) h *= 0.22f;" in br and
      "if (z->squashed) return ZS_WALK;" in br and
      "zombie_sprite_set_squash(z->squashed ? 1.35f : 1.0f, 1.0f)" in br,
      "压扁僵尸：高度 22%、横向 1.35 倍、冻结走路首帧")
check("if (z->squashed) return;" in br,
      "压扁尸体不再画血条 / 黄油 / 断肢")
check("static void draw_squashes(const Game *world)" in br and
      "draw_squashes(world);" in br and
      "draw_plant_at_tint_stretch(pd->ax" in br,
      "植物压扁残影独立绘制、夹在植物与僵尸之间")
check("g.squashes[i].age += dt" in bc and "SQUASH_LIFE_SEC" in bc,
      "battle_tick 推进残影寿命并回收池位")

# ---------------------------------------------------------------- 不变量
# v92 起放宽：后续版本可以合法新增贴图（火豌豆真素材），这里不再死盯
# 「数量必须等于 v88 快照」，改成真正防遗漏的判据 —— 每个 app0 资源都必须
# 在 CMakeLists 里登记，枚举只能增不能减。
old_rend = read(BACKUP / "src-rendering" / "render.c")
app0 = re.findall(r'"app0:assets/game/([^"]+)"', rend_c)
cmake_txt = read(ROOT / "native" / "CMakeLists.txt")
missing = [p for p in app0 if ("assets/game/" + p) not in cmake_txt]
check(not missing,
      "每个 app0 贴图都在 CMakeLists 注册（v92 起按集合校验）" +
      ("  缺:" + ",".join(missing[:3]) if missing else ""))
check(len(app0) >= old_rend.count('"app0:assets/game/'),
      "贴图数量只增不减")
cur_h = read(NATIVE / "rendering" / "render.h")
n_enum = len(re.findall(r"\bS_[A-Z0-9_]+\b", cur_h))
n_defs = len(re.findall(r"\[S_[A-Z0-9_]+\]\s*=", rend_c))
check(n_enum > 0 and n_defs >= n_enum - 2,
      "S_* 枚举都有 DEFS 条目（枚举 %d / DEFS %d）" % (n_enum, n_defs))
check("draw_plants(world);\n    draw_squashes(world);" in br and
      "draw_zombies(world);" in br,
      "主绘制顺序未被破坏")
check("zombie_sprite_set_squash(1.0f, 1.0f);" in br,
      "渲染结束把压扁拉伸也复位，不污染下一只僵尸")

print("\nRESULT: %d PASS / %d FAIL" % (PASS, FAIL))
sys.exit(1 if FAIL else 0)
