# -*- coding: utf-8 -*-
"""生成 native/src/orig/td_plant_intros.h（植物图鉴「一句话介绍」表）。

用法（仓库根目录）：
    python3 tools/gen_plant_intros.py

为什么要生成
------------
图鉴右侧的植物介绍此前只有一个手写的 AWARD_DESCRIPTIONS（204 条），
其余 150 株植物点开是空白的。原作把这段文本放在**种子包资源**里：

    Asset/Anime/Character/Plant/<章节>/<植物>/Packet/Plant<X>.res
        describe            -> TOWERDEFENSE_PLANT_<X>_EXPRESTION
        handbookDescribe    -> TOWERDEFENSE_PLANT_<X>_HANDBOOK_EXPRESTION
        handbookStory       -> TOWERDEFENSE_PLANT_<X>_HANDBOOK_STORY

（游戏里确实是 _EXPRESTION 这个拼写，不是 _DESCRIPTION。）
这些 key 再经 Asset/Translate/Translate.zh.translation 翻成中文。本脚本把
pck 里 349 份 Packet 资源全扫一遍，取出 key 再解出中文，一次覆盖全部有
官方文案的植物。

数据源
------
  1. resources/hybrid_game/*.pck 里的 Packet/*.res —— 权威 key
     （按资源文件名映射 saveName；文件名和 saveName 不一致的，用
       saveName 反推 key 兜底，例如 PlantDoomShroom -> ..._DOOMSHROOM_EXPRESTION）
  2. work/fontdump/Translate.zh.translation —— 官方中文
     缺失时先跑：
       python3 tools/pck_tool.py cat <pck> Asset/Translate/Translate.zh.translation \
               work/fontdump/Translate.zh.translation
  3. native/src/orig/td_plant.h —— 输出顺序与植物表一致

同时导出一份 work/plant_intros_full.json（describe/handbook/story 全字段），
以后要做「获取方式 / 韧性 / 特点」正文时不用再解一遍包。

覆盖率：354 株里 351 株有官方中文介绍。剩下 3 株（PlantCaltropMelon /
PlantHypnoSeed / PlantLmitater）原作连中文名都没有（cnName 还是英文占位），
translate 表里查不到，保持空缺，图鉴里只显示阳光/冷却一行。
"""
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TOOLS = os.path.join(ROOT, "tools")
if TOOLS not in sys.path:
    sys.path.insert(0, TOOLS)

PCK = os.path.join(ROOT, "resources", "hybrid_game",
                   "植物大战僵尸杂交版发布版0.30.0.Csharp.pck")
TD_PLANT = os.path.join(ROOT, "native", "src", "orig", "td_plant.h")
OUT_H = os.path.join(ROOT, "native", "src", "orig", "td_plant_intros.h")
OUT_JSON = os.path.join(ROOT, "work", "plant_intros_full.json")

KEY_RE = re.compile(rb"TOWERDEFENSE_[A-Z0-9_]+")
PACKET_RE = re.compile(r"/Packet/(Plant[^/]*)\.res$")

SUFFIX = {
    "_HANDBOOK_EXPRESTION": "handbook",
    "_HANDBOOK_STORY": "story",
    "_EXPRESTION": "describe",
    "_NAME": "title",
}


def read_plants():
    """从 td_plant.h 取 (saveName, cnName)，保持表内顺序。"""
    txt = open(TD_PLANT, encoding="utf-8", errors="replace").read()
    return re.findall(r'\{\s*"([A-Za-z0-9_]+)"\s*,\s*"([^"]*)"', txt)


def guess_key(save_name, suffix):
    """saveName 反推翻译 key：PlantPeaShooter -> TOWERDEFENSE_PLANT_PEASHOOTER。"""
    base = save_name[5:] if save_name.startswith("Plant") else save_name
    return "TOWERDEFENSE_PLANT_%s%s" % (base.upper(), suffix)


def scan_packets(pck):
    """扫 pck 里所有 Packet/Plant*.res，返回 {资源文件名: {字段: key}}。"""
    out = {}
    for e in pck.entries:
        m = PACKET_RE.search(e["path"])
        if not m:
            continue
        data = pck.read(e)
        rec = {}
        for raw in set(KEY_RE.findall(data)):
            key = raw.decode()
            for suf, field in SUFFIX.items():
                if key.endswith(suf):
                    # _HANDBOOK_EXPRESTION 也以 _EXPRESTION 结尾，先判长的
                    if field in rec and len(suf) < len(rec[field]):
                        continue
                    if field == "describe" and key.endswith("_HANDBOOK_EXPRESTION"):
                        continue
                    rec[field] = key
                    break
        out[m.group(1)] = rec
    return out


def main():
    from pvztool.formats.pck_tool import Pck
    from pvz_i18n import Translation

    if not os.path.exists(PCK):
        print("找不到 pck：%s" % PCK)
        return 1
    tr_path = os.path.join(ROOT, "work", "fontdump", "Translate.zh.translation")
    if not os.path.exists(tr_path):
        print("找不到翻译表：%s\n先执行：\n"
              "  python3 tools/pck_tool.py cat \"%s\" "
              "Asset/Translate/Translate.zh.translation %s"
              % (tr_path, PCK, tr_path))
        return 1

    plants = read_plants()
    pck = Pck(PCK)
    packets = scan_packets(pck)
    pck.close()
    tr = Translation()

    records = []
    stat = {"official": 0, "fallback": 0, "none": 0}
    missing = []
    for save, cn in plants:
        rec = dict(packets.get(save) or {})   # 文件名直配
        for suffix, field in (("_EXPRESTION", "describe"),
                              ("_HANDBOOK_EXPRESTION", "handbook"),
                              ("_HANDBOOK_STORY", "story"),
                              ("_NAME", "title")):
            if not rec.get(field):
                k = guess_key(save, suffix)
                # 只有翻译表里真有这条才采信，避免写进一堆死 key
                if tr.get(k):
                    rec[field] = k
        out = {"name": save, "cn": cn}
        for field in ("title", "describe", "handbook", "story"):
            k = rec.get(field)
            out[field] = tr.get(k) if k else None
        if out["title"]:
            out["cn"] = out["title"]
        if out["describe"]:
            stat["official"] += 1
            records.append(out)
        else:
            stat["none"] += 1
            missing.append(save)

    # 全字段留档，方便以后补「获取方式/韧性/特点」正文
    dump = {r["name"]: {k: r[k] for k in ("cn", "describe", "handbook", "story")}
            for r in records}
    os.makedirs(os.path.dirname(OUT_JSON), exist_ok=True)
    with open(OUT_JSON, "w", encoding="utf-8", newline="\n") as f:
        json.dump(dump, f, ensure_ascii=False, indent=1)

    def cstr(s):
        # 这里只输出 describe，实测没有引号/反斜杠/换行；仍做一次转义保底
        return '"%s"' % s.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n")

    rows = "\n".join('\t{ %s, %s },' % (cstr(r["name"]), cstr(r["describe"]))
                     for r in records)
    text = """/* 自动生成，勿手改 —— 生成器：tools/gen_plant_intros.py
 *
 * 植物图鉴右侧的「一句话介绍」原文。
 *
 * 来源：杂交版 pck 里每株植物的 Packet/Packet.res
 *   describe -> TOWERDEFENSE_PLANT_<X>_EXPRESTION（游戏里就是这个拼写）
 * 中文取自 Asset/Translate/Translate.zh.translation，与游戏内图鉴逐字一致。
 *
 * 共 %d 条，顺序与 td_plant.h 一致；name 就是 saveName，可直接 strcmp。
 * 表外植物（%s）原作没有中文文案，图鉴里只显示阳光/冷却。
 */
#ifndef TD_PLANT_INTROS_H
#define TD_PLANT_INTROS_H

#include <string.h>

typedef struct { const char *name; const char *description; } PlantIntro;
#define TD_PLANT_INTRO_COUNT ((int)(sizeof(TD_PLANT_INTROS)/sizeof(TD_PLANT_INTROS[0])))

static const PlantIntro TD_PLANT_INTROS[] = {
%s
};

/* 图鉴右侧 / 奖励页共用：saveName -> 一句话介绍，查不到返回 NULL。 */
static inline const char *plant_intro_desc(const char *save_name) {
\tint i;
\tif (!save_name) return NULL;
\tfor (i = 0; i < TD_PLANT_INTRO_COUNT; i++)
\t\tif (!strcmp(save_name, TD_PLANT_INTROS[i].name))
\t\t\treturn TD_PLANT_INTROS[i].description;
\treturn NULL;
}

#endif /* TD_PLANT_INTROS_H */
""" % (len(records), " / ".join(missing) if missing else "无", rows)

    with open(OUT_H, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)
    print("wrote %s: %d entries, %d bytes" % (OUT_H, len(records), len(text.encode("utf-8"))))
    print("describe 覆盖 %d / %d（缺 %d）" % (stat["official"], len(plants), stat["none"]))
    if missing:
        print("缺官方文案：" + ", ".join(missing))
    return 0


if __name__ == "__main__":
    sys.exit(main())
