#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v124：失败演出「僵尸吃掉了你的脑子」的音效 / 动效还原校验。

用户反馈：失败时没有对应的音效。原作行为取自
  resources/pvz_src/TowerDefenseZombieWon.cs::LevelFail()
  Asset/Config/Audio/AudioResource.json（pck 内）
  Asset/Audio/Sfx/Npc/CrazyDave/CrazyDaveScream.tres（AudioStreamRandomizer）
  Asset/Anime/ZombieWon/ZombiesWon.tscn / .res（帧率、clip、缩放曲线）

校验分四组：
  A 原作证据可读且数值与 C 常量一致（直接从 .pck 解析，不手抄）
  B C 侧音频接线：AudioStopAll + ZombieWon(t=0) + 惨叫(t=2.0)
  C 常驻 PCM 三份音已生成且表/文件字节数一致
  D 视觉时间轴仍与音效共用 end_timer，未被改回旧近似值

运行：python tools/verify_v124.py
"""
from __future__ import annotations

import json
import re
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

from pvztool.formats.pck_tool import Pck          # noqa: E402
import pvztool.formats.godot_res4 as G            # noqa: E402

SRC = ROOT / "native" / "src"
PCK = ROOT / "resources" / "hybrid_game" / "植物大战僵尸杂交版发布版0.30.0.Csharp.pck"
DECOMP = ROOT / "resources" / "pvz_src" / "TowerDefenseZombieWon.cs"

failures: list[str] = []
checks = 0


def check(cond, label):
    global checks
    checks += 1
    if not cond:
        failures.append(label)
        print("  FAIL  " + label)
    else:
        print("  ok    " + label)


def read(p: Path) -> str:
    try:
        return p.read_text(encoding="utf-8", errors="replace")
    except OSError:
        return ""


def macro(src: str, name: str):
    m = re.search(r"#define\s+" + name + r"\s+([0-9.]+)f?\b", src)
    return float(m.group(1)) if m else None


def uint_macro(src: str, name: str):
    """SFX_PCM_COUNT / BYTES 带 u 后缀，macro() 的 \\b 会失配。"""
    m = re.search(r"#define\s+" + name + r"\s+(\d+)u\b", src)
    return int(m.group(1)) if m else None


print("== A. 原作证据（pck 直读） ==")
pck = Pck(str(PCK))

# A1 音频注册表
e = pck.find("Asset/Config/Audio/AudioResource.json")
reg = json.loads(pck.read(e).decode("utf-8-sig", "replace")) if e else {}
check(reg.get("ZombieWon") == "uid://bwuxsppxk1aqa",
      "A1 AudioResource.json: ZombieWon -> BGM/ZombieWon.ogg")
check(reg.get("CrazyDaveScream") == "uid://xa331u64glfe",
      "A2 AudioResource.json: CrazyDaveScream -> uid 指向 .tres")

# A3 惨叫其实是随机两个短音
e = pck.find("Asset/Audio/Sfx/Npc/CrazyDave/CrazyDaveScream.tres")
tres = pck.read(e).decode("utf-8", "replace") if e else ""
check("AudioStreamRandomizer" in tres and "streams_count = 2" in tres,
      "A3 CrazyDaveScream 是 AudioStreamRandomizer，2 条流")
check("CrazyDaveScream1.ogg" in tres and "CrazyDaveScream2.ogg" in tres,
      "A4 两条流是 CrazyDaveScream1 / 2（不是同名长音）")

# A5 动画：timeScale / 帧率 / clip / 缩放曲线
e = pck.find("Asset/Anime/ZombieWon/ZombiesWon.tscn")
tscn = pck.read(e).decode("utf-8", "replace") if e else ""
ts = re.search(r"timeScale\s*=\s*([0-9.]+)", tscn)
time_scale = float(ts.group(1)) if ts else 0.0
check(abs(time_scale - 0.25) < 1e-9, "A5 ZombiesWon.tscn timeScale = 0.25")

e = pck.find(".godot/exported/adobe_animate/Asset/Anime/ZombieWon/ZombiesWon.res")
res_props = {}
if e:
    with tempfile.NamedTemporaryFile(suffix=".res", delete=False) as tmp:
        tmp.write(pck.read(e))
        tmp_path = tmp.name
    pr = G.load_file(tmp_path)
    for _pth, _rtype, props in pr.read_all():
        if props.get("sliceTransforms"):
            res_props = props
            break
    Path(tmp_path).unlink(missing_ok=True)

frame_rate = float(res_props.get("frameRate") or 0)
clips = res_props.get("clips") or {}
idle = None
d = clips.get("__dict__") if isinstance(clips, dict) else None
if isinstance(d, dict):
    idle = d.get('"Idle"') or d.get("Idle")
tr = res_props.get("sliceTransforms") or []
n_frames = len(tr) // 6
first_sx = tr[0] if tr else 0.0
zoom_frame = next((i for i in range(n_frames) if tr[6 * i] >= 0.999), -1)
check(frame_rate == 120.0 and idle == [0, 115],
      "A6 .res: frameRate=120，clips[Idle]=[0,115]（116 帧）")
check(n_frames == 116 and zoom_frame == 55,
      "A7 .res: sliceTransforms 116 帧，第 55 帧放大到 sx=1.0")
check(abs(first_sx - 0.016815) < 1e-5,
      "A8 .res: 首帧 sx=%.6f" % first_sx)

pck.close()

common = read(SRC / "battle" / "battle_common.h")
fps = macro(common, "LOSE_WON_FPS")
zframe = macro(common, "LOSE_ZOOM_FRAME")
clip_n = macro(common, "LOSE_CLIP_FRAMES")
zoom_sec = macro(common, "LOSE_ZOOM_SEC")
zoom_min = macro(common, "LOSE_ZOOM_MIN")
present = macro(common, "LOSE_PRESENT_SEC")
scream_at = macro(common, "LOSE_SCREAM_AT")
check(fps is not None and abs(fps - frame_rate * time_scale) < 1e-6,
      "A9 C 的 LOSE_WON_FPS = 120 × 0.25 = 30")
check(zframe == zoom_frame and clip_n == n_frames,
      "A10 C 的放大帧号 / clip 帧数与 .res 逐帧一致")
check(zoom_sec is not None and abs(zoom_sec - zoom_frame / fps) < 1e-5,
      "A11 LOSE_ZOOM_SEC = 55/30 = 1.833333")
check(present is not None and abs(present - n_frames / fps) < 1e-5,
      "A12 LOSE_PRESENT_SEC = 116/30 = 3.866667（AnimeCompleted 才弹框）")
check(zoom_min is not None and abs(zoom_min - first_sx) < 1e-5,
      "A13 LOSE_ZOOM_MIN 与 .res 首帧 sx 一致")

zwon = read(DECOMP)
check("AudioStopAll()" in zwon and 'AudioPlay("ZombieWon"' in zwon,
      "A14 LevelFail: 先停全部音频再播 ZombieWon")
check("CreateTimer(2.0" in zwon and 'AudioPlay("CrazyDaveScream"' in zwon,
      "A15 LevelFail: await 2.0s 后播惨叫")
check("ShakeSprite()" in zwon and "for (int i = 0; i < 5; i++)" in zwon,
      "A16 同帧触发 5 次抖动")

print("== B. C 侧音频接线 ==")
la = read(SRC / "battle" / "battle_lose_audio.h")
battle_c = read(SRC / "battle" / "battle.c")
internal = read(SRC / "battle" / "battle_internal.h")
audio_h = read(SRC / "audio" / "audio.h")
audio_bgm = read(SRC / "audio" / "audio_bgm.c")

check("battle_lose_audio_event" in la and "LOSE_AUDIO_EV_START_SCREAM" in la,
      "B1 独立纯逻辑状态机存在（host probe 可单编）")
check(re.search(r"BattleLoseAudio\s+lose_audio", internal) is not None,
      "B2 Game 带 lose_audio 状态（battle_start memset 自动复位）")
check("battle_lose_audio_tick();" in battle_c and "battle_lose_audio_event" in battle_c,
      "B3 battle_update 每帧推进失败音时间轴")
tail = battle_c.split("int battle_update(float dt)")[-1]
check(tail.rfind("battle_tick(dt)") < tail.rfind("battle_lose_audio_tick();")
      and "return BATTLE_RESTARTED;" in tail,
      "B4 音频 tick 在 battle_tick 之后、重开分支已提前 return（ST_LOSE 当帧起播）")
check(re.search(r"audio_sfx_stop_all\(\);[\s\S]{0,220}?audio_bgm_stop_now\(\);[\s\S]{0,220}?audio_sfx_play\(LOSE_AUDIO_SFX_WON\)",
                battle_c) is not None,
      "B5 t=0: AudioStopAll（SFX 全清 + BGM 硬切）再 ZombieWon")
check("audio_sfx_play_names(screams, 2)" in battle_c
      and "LOSE_AUDIO_SFX_SCREAM1" in battle_c and "LOSE_AUDIO_SFX_SCREAM2" in battle_c,
      "B6 t=%.1f: 轮播两个惨叫短音" % (scream_at or 0))
check("audio_bgm_stop_now" in audio_h and "void audio_bgm_stop_now(void)" in audio_bgm,
      "B7 audio_bgm_stop_now 已实现（不走 360ms 淡出）")
check("s_gain = 0" in audio_bgm.split("void audio_bgm_stop_now(void)")[-1][:600],
      "B8 硬切把增益直接归零")

print("== C. 常驻 PCM 与音频表 ==")
gen = read(ROOT / "tools" / "gen_sfx_pcm.py")
resident = re.search(r'RESIDENT\s*=\s*"""([\s\S]*?)"""', gen)
names = set(resident.group(1).split()) if resident else set()
for nm in ("ZombieWon", "CrazyDaveScream1", "CrazyDaveScream2"):
    check(nm in names, "C RESIDENT 含 %s" % nm)
check("CrazyDaveScream" not in names,
      "C 未把同名 2.78s 长音误当惨叫源（Randomizer 只播 1/2）")

tbl = read(SRC / "audio" / "sfx_pcm_table.h")
cnt = uint_macro(tbl, "SFX_PCM_COUNT")
size = uint_macro(tbl, "SFX_PCM_BYTES")
rows = re.findall(r'\{\s*"([^"]+)",\s*(\d+)u,\s*(\d+)u', tbl)
for nm in ("ZombieWon", "CrazyDaveScream1", "CrazyDaveScream2"):
    check(any(r[0] == nm for r in rows), "C sfx_pcm_table.h 含 %s" % nm)
blob = ROOT / "native" / "assets" / "game" / "audio" / "sfx_pcm" / "sfx.pcm"
check(blob.is_file() and blob.stat().st_size == int(size or -1),
      "C sfx.pcm 字节数 == SFX_PCM_BYTES（audio_sfx_init 会拒绝不匹配）")
check(int(cnt or 0) == len(rows), "C SFX_PCM_COUNT == 表行数")
check(int(cnt or 0) >= 104, "C 常驻音效至少 104 个（v123 的 101 + 本轮 3）")

deployed = ROOT / "vpk" / "PVZH" / "assets" / "game" / "audio" / "sfx_pcm" / "sfx.pcm"
if deployed.is_file() and deployed.stat().st_size != blob.stat().st_size:
    print("  NOTE  数据包 sfx.pcm 仍是上一批（%d B），与现行 eboot 配对；"
          "本轮按用户要求不出 VPK，统一重编时 build.sh 会同步。" % deployed.stat().st_size)
else:
    print("  NOTE  数据包 sfx.pcm 已与源码同步。")

print("== D. 视觉与音频共用一条时间轴 ==")
render_b = read(SRC / "battle" / "battle_render.c")
input_c = read(SRC / "battle" / "battle_input.c")
check("LOSE_PRESENT_SEC" in render_b and "LOSE_SCREAM_AT" in render_b,
      "D1 渲染层用同一组 LOSE_* 常量")
check(re.search(r"LOSE_PRESENT_SEC\s*\+\s*LOSE_CONFIRM_DELAY", input_c) is not None,
      "D2 输入门控仍 = 演出时长 + 0.5s 防误触")
check("3.2f" not in common and "1.0f    /* 原版 12 帧" not in common,
      "D3 v79 的 PvZ1 近似常量已退场")
check('"游戏结束"' in render_b and "spr(S_ZOMBIES_WON)" in render_b,
      "D4 脑子贴图与「游戏结束」对话框仍在")
check("未复刻" not in read(ROOT / "tools" / "verify_v79.py"),
      "D5 v79 说明文档不再声称 Vita 无音频系统")

print()
print("checks=%d failures=%d" % (checks, len(failures)))
if failures:
    print("FAILED:")
    for f in failures:
        print("  - " + f)
    sys.exit(1)
print("ALL PASS")
