#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v79 失败演出（僵尸吃掉了你的脑子）静态校验。

复核 2026-11-05 用户报的「失败动画和杂交版/原版不一致」：
native 旧实现是僵尸一进房子就瞬间盖一层红色半透明 + 写「失败」两字，
既没有渐暗、也没有「僵尸吃掉了你的脑子！」演出画面和惨叫抖动。

原作依据（交叉核对两条线）：
  PVZ_Hybrid/pvz_src_decompiled/pvz_src/TowerDefenseZombieWon.cs
    LevelFail(): AudioStopAll + ZombieWon 音乐；精灵可见并开始播放；
      TweenProperty(ColorRect,"modulate:a",0.5,1.0)  -> 1 秒渐暗到 alpha .5
      await CreateTimer(2.0)                        -> 2 秒
      CrazyDaveScream + ShakeSprite()               -> 惨叫 + 抖动
      ShakeSprite(): 5 次 x 0.05s, RandRange(-10,10)
    AnimeCompleted(): 隐藏精灵 + DialogCreate("BattleFail")
  .../DialogBoxBattleFail/DialogBoxBattleFail.tscn   文案「游戏结束」+ 再试一次 / 返回菜单
  .../ZombieWon/TowerDefenseZombieWon.tscn           ColorRect 纯黑、初始 alpha 0、position (540,300)
  .../Asset/Anime/ZombieWon/ZombiesWon.tscn          imageAtlasSize = (564,468)
  pvz原版、杂交版github代码参考/ports/PVZ-XPLAT-main/src/Lawn/CutScene.cpp
    LostTimeBrainGraphicStart=6000 / Shake=7000 / CancelShake=8000 / End=11000
    REANIM_ZOMBIES_WON 的 mAnimRate = 12.0
  .../Resources/reanim/ZombiesWon.reanim             fps=24, 25 帧, 前 12 帧 sx 0.017 -> 1.0

native 修复（v79 视觉 / v124 音频 + 帧率）：
  0~1s 黑幕渐入 0->0.5；0~1.833s 脑子图按杂交版 ZombiesWon.res 的
  55 帧放大曲线 0.016815->1.0；2.0s 起抖动 5x0.05s ±10px 并播惨叫；
  3.867s 隐藏贴图并显示「游戏结束」对话框；4.367s 后才允许按键返回，
  胜利结算保持原 0.5s 不变。
v124 补齐音频：AudioStopAll -> ZombieWon(t=0) -> CrazyDaveScream1/2(t=2.0)，
  三份 PCM 由 tools/gen_sfx_pcm.py 常驻，接线与随机音源考证见 verify_v124.py。
  咀嚼声属于原版 PVZ CutScene.cpp 的 11 秒过场，杂交版没有，不复刻。

只做静态断言（不依赖 VitaSDK / 真机）：
    python tools/verify_v79.py
"""
import math
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "native" / "src"
DECOMP = ROOT / "PVZ_Hybrid" / "pvz_src_decompiled" / "pvz_src"
PCK = ROOT / "work" / "pck_extract"
XPLAT = ROOT / "pvz原版、杂交版github代码参考" / "ports" / "PVZ-XPLAT-main"

failures = []
checks = 0
skips = 0


def check(cond, label):
    global checks
    checks += 1
    if not cond:
        failures.append(label)
        print("  FAIL  " + label)
    else:
        print("  ok    " + label)


def read(path):
    try:
        return path.read_text(encoding="utf-8", errors="replace")
    except OSError as e:
        print("  WARN  cannot read %s: %s" % (path.name, e))
        return ""


def num(src, macro):
    # 整数常量（LOSE_SHAKE_COUNT 5）没有 f 后缀，浮点常量有。
    m = re.search(r"#define\s+" + macro + r"\s+([0-9.]+)f?\b", src)
    return float(m.group(1)) if m else None


print("== 1. 杂交版反编译源码：失败演出时序 ==")
zwon = read(DECOMP / "TowerDefenseZombieWon.cs")
if not zwon:
    skips += 12
else:
    check("LevelFail(bool playAnime = true)" in zwon, "存在 LevelFail 演出入口")
    check("AudioStopAll()" in zwon, "失败时停止全部音频")
    check('AudioPlay("ZombieWon"' in zwon, "播放 ZombieWon 音乐")
    check('TweenProperty' in zwon and '0.5' in zwon and '1.0' in zwon,
          "ColorRect 在 1.0s 内渐入到 alpha 0.5")
    check('CreateTimer(2.0' in zwon, "2.0 秒后触发惨叫")
    check('CrazyDaveScream' in zwon, "2.0 秒播放 CrazyDaveScream")
    check('ShakeSprite()' in zwon, "2.0 秒调用 ShakeSprite")
    check('for (int i = 0; i < 5; i++)' in zwon, "抖动 5 次")
    check('CreateTimer(0.05' in zwon, "每次抖动间隔 0.05 秒")
    check('GD.RandRange(-10, 10)' in zwon, "抖动幅度 ±10 像素")
    check('new Vector2(540f, 300f)' in zwon, "精灵基准位置 (540,300)")
    check('DialogCreate("BattleFail")' in zwon, "演出结束后弹 BattleFail 对话框")
    check('clip != "Idle"' in zwon and 'Visible = false' in zwon,
          "AnimeCompleted 隐藏精灵后再弹对话框")

print("== 2. 杂交版场景：黑幕 / 演出图 / 对话框文案 ==")
tscn = read(PCK / "Prefab" / "TowerDefense" / "GUI" / "InGame" / "ZombieWon" /
            "TowerDefenseZombieWon.tscn")
check('modulate = Color(1, 1, 1, 0)' in tscn, "黑幕初始完全透明")
check('color = Color(0, 0, 0, 1)' in tscn, "ColorRect 是纯黑")
check('position = Vector2(540, 300)' in tscn, "演出精灵放在 (540,300)")
check('visible = false' in tscn, "演出精灵初始不可见")

anime_tscn = read(PCK / "Asset" / "Anime" / "ZombieWon" / "ZombiesWon.tscn")
check('imageAtlasSize = Vector2(564, 468)' in anime_tscn,
      "演出贴图画布 564x468")
check('Animation/Clip = "Idle"' in anime_tscn, "动画 clip 为 Idle")

fail_tscn = read(PCK / "Prefab" / "GUI" / "DialogBox" / "DialogBoxGeneral" /
                 "DialogBoxBattleFail" / "DialogBoxBattleFail.tscn")
check('游戏结束' in fail_tscn, "失败对话框文案是「游戏结束」而非「失败」")
check('再试一次' in fail_tscn and '返回菜单' in fail_tscn,
      "对话框带再试一次 / 返回菜单按钮")

print("== 3. 原版 PVZ：精确时序与放大曲线 ==")
cutscene = read(XPLAT / "src" / "Lawn" / "CutScene.cpp")
for k, v in (("LostTimePanRightStart", "1500"), ("LostTimePanRightEnd", "3500"),
             ("LostTimeBrainGraphicStart", "6000"), ("LostTimeBrainGraphicShake", "7000"),
             ("LostTimeBrainGraphicCancelShake", "8000"),
             ("LostTimeBrainGraphicEnd", "11000"), ("LostTimeEnd", "11000")):
    m = re.search(r"static const int\s+" + k + r"\s*=\s*(\d+)", cutscene)
    check(bool(m) and m.group(1) == v, "CutScene.cpp %s = %s" % (k, v))
check('mAnimRate = 12.0f' in cutscene, "REANIM_ZOMBIES_WON 播放速率 12fps")
check('FOLEY_SCREAM' in cutscene and 'FOLEY_CHOMP' in cutscene,
      "原版有惨叫与两次咀嚼音效")

reanim = read(XPLAT / "Resources" / "reanim" / "ZombiesWon.reanim")
check('<fps>24</fps>' in reanim, "reanim 定义帧率 24")
tracks = re.findall(r"<track>(.*?)</track>", reanim, re.S)
zw_track = [t for t in tracks if "<name>ZombiesWon</name>" in t]
check(len(zw_track) == 1, "存在名为 ZombiesWon 的图层")
frames = re.findall(r"<t>(.*?)</t>", zw_track[0], re.S) if zw_track else []
check(len(frames) == 25, "ZombiesWon 图层共 25 帧")
first = re.search(r"<sx>([0-9.]+)</sx>", frames[0]) if frames else None
last = re.search(r"<sx>([0-9.]+)</sx>", frames[11]) if len(frames) > 11 else None
check(bool(first) and abs(float(first.group(1)) - 0.017) < 1e-6,
      "首帧缩放 sx=0.017")
check(bool(last) and abs(float(last.group(1)) - 1.0) < 1e-6,
      "第 12 帧放大到 sx=1.0")

print("== 4. native 常量与原作对齐 ==")
common = read(SRC / "battle" / "battle_common.h")
expect = {
    "LOSE_FADE_SEC": 1.0, "LOSE_FADE_ALPHA": 0.5,
    # v124：不再用 PvZ1 reanim 的 12 帧 @12fps / 3.2s 近似，
    # 改按杂交版 ZombiesWon.res（frameRate 120 × timeScale 0.25 = 30fps，
    # Idle=[0,115] 共 116 帧，第 55 帧放大到 sx=1.0）实算。
    "LOSE_WON_FPS": 30.0, "LOSE_ZOOM_FRAME": 55, "LOSE_CLIP_FRAMES": 116,
    "LOSE_ZOOM_SEC": 55.0 / 30.0, "LOSE_ZOOM_MIN": 0.016815,
    "LOSE_SCREAM_AT": 2.0, "LOSE_SHAKE_STEP": 0.05,
    "LOSE_SHAKE_COUNT": 5, "LOSE_SHAKE_PX": 10.0,
    "LOSE_PRESENT_SEC": 116.0 / 30.0, "LOSE_CONFIRM_DELAY": 0.5,
    "LOSE_WON_W": 564.0, "LOSE_WON_H": 468.0,
}
for k, v in expect.items():
    got = num(common, k)
    check(got is not None and abs(got - v) < 1e-6, "%s = %.3f" % (k, v))

print("== 5. 演出贴图与资源注册 ==")
png = ROOT / "native" / "assets" / "game" / "zombies_won.png"
check(png.is_file(), "zombies_won.png 已生成")
if png.is_file():
    head = png.read_bytes()[:29]
    w, h, bd, ct = struct.unpack(">IIBB", head[16:26])
    check((w, h) == (564, 468), "贴图尺寸 564x468，与原版/杂交版一致")
    check(ct == 6, "贴图是 RGBA（黑底已转透明），可叠在渐暗黑幕上")
    check(len(head) >= 29 and bd == 8, "8bit 通道")

render_h = read(SRC / "rendering" / "render.h")
render_c = read(SRC / "rendering" / "render.c")
cmake = read(ROOT / "native" / "CMakeLists.txt")
check("S_ZOMBIES_WON" in render_h, "render.h 注册 S_ZOMBIES_WON")
check("app0:assets/game/zombies_won.png" in render_c,
      "render.c DEFS 指向 app0 演出贴图")
check(re.search(r"FILE\s+assets/game/zombies_won\.png\s+assets/game/zombies_won\.png",
                cmake) is not None,
      "CMakeLists 把演出贴图打进 vpk（缺这行真机会白屏）")

print("== 6. 触发 / 输入门控 / 绘制分支 ==")
zombies_c = read(SRC / "battle" / "battle_zombies.c")
input_c = read(SRC / "battle" / "battle_input.c")
render_b = read(SRC / "battle" / "battle_render.c")

check(re.search(r"state\s*=\s*ST_LOSE;[\s\S]{0,120}?end_timer\s*=\s*0\.0f;",
                zombies_c) is not None,
      "失败触发时把 end_timer 归零，演出从 0 起算")
check(re.search(r"LOSE_PRESENT_SEC\s*\+\s*LOSE_CONFIRM_DELAY", input_c) is not None,
      "输入门控等到演出结束 + 防误触后才放行")
check(re.search(r"state\s*==\s*ST_WIN", input_c) is not None
      and "VICTORY_DURATION" in input_c and "LOSE_CONFIRM_DELAY" in input_c,
      "胜利结算走独立的 VICTORY_DURATION 门控，不受失败演出常量影响")

check('RGBA8(0, 0, 0, (unsigned int)(fade * 255.0f' in render_b,
      "黑幕是纯黑渐入，不再是瞬间的红色覆盖")
check("LOSE_FADE_SEC" in render_b and "LOSE_FADE_ALPHA" in render_b,
      "渐暗时长/目标 alpha 用共享常量")
check("LOSE_ZOOM_MIN" in render_b and "LOSE_ZOOM_SEC" in render_b,
      "脑子贴图按 reanim 曲线 0.017->1.0 放大")
check("spr(S_ZOMBIES_WON)" in render_b and "LOSE_WON_H * z" in render_b,
      "绘制原版演出贴图并按 z 缩放")
check("LOSE_SCREAM_AT" in render_b and "LOSE_SHAKE_COUNT" in render_b,
      "2.0s 起按 5 次抖动")
check('"游戏结束"' in render_b, "结算文案对齐杂交版「游戏结束」")
check('"失败"' not in render_b.split("static void draw_overlays")[-1],
      "旧的「失败」大字已移除")
check("world->end_timer >= LOSE_PRESENT_SEC" in render_b,
      "演出期间不显示返回提示（原版过场不可跳过）")
check('vita2d_draw_rectangle(290, 170, 380, 200' in render_b,
      "结算阶段画出对话框底板")

print("== 7. 时间轴模拟（常量全部从 battle_common.h 实读，避免模拟自成一套） ==")
FADE = num(common, "LOSE_FADE_SEC")
ZOOM = num(common, "LOSE_ZOOM_SEC")
SCREAM = num(common, "LOSE_SCREAM_AT")
STEP = num(common, "LOSE_SHAKE_STEP")
COUNT = int(num(common, "LOSE_SHAKE_COUNT"))
PRESENT = num(common, "LOSE_PRESENT_SEC")
DELAY = num(common, "LOSE_CONFIRM_DELAY")
ZMIN = num(common, "LOSE_ZOOM_MIN")
FPS = num(common, "LOSE_WON_FPS")
ZFRAME = num(common, "LOSE_ZOOM_FRAME")
CLIP = num(common, "LOSE_CLIP_FRAMES")
check(abs(ZOOM - ZFRAME / FPS) < 1e-5 and abs(PRESENT - CLIP / FPS) < 1e-5,
      "放大/演出时长 = 帧数 ÷ 30fps（ZombiesWon.res 直读值）")


def phase(t):
    fade = 0.5 * t / FADE if t < FADE else 0.5
    z = ZMIN + (1.0 - ZMIN) * t / ZOOM if t < ZOOM else 1.0
    shaking = SCREAM <= t < SCREAM + STEP * COUNT
    return fade, z, shaking, (t < PRESENT)


f, z, sh, showing = phase(0.0)
check(abs(f) < 1e-9 and abs(z - ZMIN) < 1e-9 and not sh and showing,
      "t=0: 全透明、贴图 sx=%.6f、无抖动、演出开始" % ZMIN)
f, z, sh, showing = phase(0.5)
check(abs(f - 0.25) < 1e-9 and 0.2 < z < 0.4 and not sh,
      "t=0.5: 黑幕 0.25、贴图仍在放大途中（未到 1.0）")
f, z, sh, showing = phase(ZOOM)
check(abs(f - 0.5) < 1e-9 and abs(z - 1.0) < 1e-9,
      "t=%.3f: 渐暗完成 0.5、贴图放大完成" % ZOOM)
ks = [int((t - SCREAM) / STEP + 1e-4) for t in
      (2.00, 2.05, 2.10, 2.15, 2.20, 2.24)]
check(ks == [0, 1, 2, 3, 4, 4], "2.0~2.25s 覆盖 5 个抖动节拍")
check("1e-4f" in render_b, "C 侧抖动节拍加了浮点 epsilon，避免退化成 4 拍")
offs = [(math.sin(k * 12.9898) * 10.0, math.cos(k * 78.2330) * 10.0)
        for k in range(5)]
check(all(abs(x) <= 10.0 and abs(y) <= 10.0 for x, y in offs)
      and len({round(x, 3) for x, _ in offs}) > 1,
      "抖动偏移确定性且在 ±10px 内、5 次各不相同")
f, z, sh, showing = phase(3.0)
check(not sh and showing and abs(z - 1.0) < 1e-9,
      "t=3.0: 抖动结束、贴图保持满尺寸（停留观感）")
f, z, sh, showing = phase(PRESENT)
check(not showing, "t=%.3f: 隐藏演出贴图，显示「游戏结束」对话框" % PRESENT)
check(abs((PRESENT + DELAY) - (116.0 / 30.0 + 0.5)) < 1e-5,
      "按键门控 = %.3fs（演出 116 帧 + 防误触 0.5）" % (PRESENT + DELAY))
check(DELAY == 0.5, "胜利结算门控仍为 0.5s")

print()
print("checks=%d failures=%d skips=%d" % (checks, len(failures), skips))
if failures:
    print("FAILED:")
    for f in failures:
        print("  - " + f)
    sys.exit(1)
print("ALL PASS")
