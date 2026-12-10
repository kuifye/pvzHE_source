# -*- coding: utf-8 -*-
"""
extract_ui.py — 把杂交版 pck 里的 UI 资源抽成「方便别的 AI 用」的格式，
供移植到最新杂交 PSV 版。

输出（默认 work/ui_out/）：
  gui/   <镜像原路径>.png        所有 Asset/Texture/GUI 图片（ctex 解码成 PNG）
  fonts/ <名字>.ttf/.woff2/...  所有字体（从 Godot RSCC 包装里抽出原始字体字节）
  scenes/<名字>.json             UI 场景（.scn 二进制 RSRC）里可读的节点/属性/资源名
  scenes/<名字>.scn             原始 .scn（留档，便于别的 AI 进一步解析）
  config/<名字>.tres           前院花园(Frontlawn)地图/关卡配置（文本）
  manifest.json                总清单：每个文件的来源 pck 路径 + 大小 + 类型 + 说明

用法：
  python extract_ui.py            # 全量
  python extract_ui.py --gui      # 只抽 GUI 图
  python extract_ui.py --fonts    # 只抽字体
  python extract_ui.py --scenes   # 只抽场景结构
  python extract_ui.py --maps     # 只抽前院花园配置
"""
import io, os, re, sys, json, argparse
from collections import OrderedDict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pck_tool import Pck
from ctex_dump import decode_ctex

PCK = r"Q:/pvzHE_psv/PVZ_Hybrid/植物大战僵尸杂交重制版/植物大战僵尸杂交版发布版0.30.0.Csharp.pck"
OUT = r"Q:/pvzHE_psv/work/ui_out"

# 场景里只要这些「UI 相关」的 .scn（其余战斗/植物动画场景不抽，省空间）
SCENE_KEYS = ("GUI", "Menu", "Choose", "Shop", "Seed", "Almanac", "Dialog",
              "Level", "Title", "Home", "Management", "MainButton")


def resolve_import(pck, import_raw):
    """从 .import 文本里解析出真实 ctex 的 res 路径。"""
    m = re.search(r'path="(res://[^"]+)"', import_raw.decode("utf-8", "replace"))
    return m.group(1)[6:] if m else None


def font_kind(raw):
    if raw[:4] == b"wOF2":
        return "woff2"
    if raw[:4] in (b"\x00\x01\x00\x00", b"true", b"OTTO", b"typ1"):
        return "ttf"
    if raw[:4] == b"wOFF":
        return "woff"
    return None


def slice_font(raw):
    """RSCC 包装里找字体签名，从签名处切到文件尾 = 原始字体字节。"""
    k = font_kind(raw)
    if k:
        i = raw.find(raw[:4])
        return raw[i:], k
    # 找不到头 4 字节签名就全文件扫描
    for sig, name in ((b"wOF2", "woff2"), (b"\x00\x01\x00\x00", "ttf"),
                      (b"true", "ttf"), (b"OTTO", "otf")):
        i = raw.find(sig)
        if i >= 0:
            return raw[i:], name
    return raw, "bin"


def ascii_strings(raw, minlen=2):
    """从二进制里抽所有可读 ASCII 串（节点名/属性名/资源引用）。"""
    out = []
    cur = bytearray()
    for b in raw:
        if 0x20 <= b <= 0x7e:
            cur.append(b)
        else:
            if len(cur) >= minlen:
                out.append(cur.decode("ascii"))
            cur = bytearray()
    if len(cur) >= minlen:
        out.append(cur.decode("ascii"))
    # 去重保序
    seen = set(); res = []
    for s in out:
        if s not in seen:
            seen.add(s); res.append(s)
    return res


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--gui", action="store_true")
    ap.add_argument("--fonts", action="store_true")
    ap.add_argument("--scenes", action="store_true")
    ap.add_argument("--maps", action="store_true")
    ap.add_argument("--out", default=OUT)
    a = ap.parse_args()
    if not (a.gui or a.fonts or a.scenes or a.maps):
        a.gui = a.fonts = a.scenes = a.maps = True

    os.makedirs(a.out, exist_ok=True)
    mpath = os.path.join(a.out, "manifest.json")
    manifest = OrderedDict()
    if os.path.exists(mpath):
        try:
            manifest = json.load(open(mpath, encoding="utf-8"))
        except Exception:
            manifest = OrderedDict()
    manifest["pck"] = PCK
    manifest["out"] = a.out
    manifest["note"] = ("Godot 运行时 PSV 上没有；这里只抽数据（图/字体/场景结构/地图配置），"
                        "目标平台用 C 场景状态机重写 UI（见 native/src/scenes/scene_menu.c 等）。")

    print("打开 pck ...")
    p = Pck(PCK)

    # ---------- GUI 图 ----------
    if a.gui:
        gui_dir = os.path.join(a.out, "gui")
        os.makedirs(gui_dir, exist_ok=True)
        items = []
        for e in p.entries:
            if "Asset/Texture/GUI" not in e["path"]:
                continue
            if e["path"].endswith(".import"):
                raw = p.read(e)
                rp = resolve_import(p, raw)
                if not rp:
                    continue
                ce = p.find(rp)
                if not ce:
                    continue
                try:
                    img, _ = decode_ctex(p.read(ce))
                except Exception as ex:
                    print("  decode fail", e["path"], ex)
                    continue
                rel = e["path"].split("Asset/Texture/GUI/", 1)[1]
                rel = rel.replace(".import", ".png")
                dest = os.path.join(gui_dir, rel)
                os.makedirs(os.path.dirname(dest), exist_ok=True)
                img.save(dest)
                items.append({"src": e["path"], "ctex": ce["path"],
                              "out": "gui/" + rel, "w": img.width, "h": img.height})
            elif e["path"].endswith(".tres") and "gui" not in e["path"].lower():
                pass
        print(f"GUI 图片: {len(items)}")
        manifest["gui"] = {"count": len(items), "files": items}

    # ---------- 字体 ----------
    if a.fonts:
        fdir = os.path.join(a.out, "fonts")
        os.makedirs(fdir, exist_ok=True)
        items = []
        for e in p.entries:
            if not e["path"].endswith(".fontdata"):
                continue
            raw = p.read(e)
            name = e["path"].rsplit("/", 1)[-1]
            base = re.sub(r"\.fontdata$", "", name)
            base = re.sub(r"-\w{32}$", "", base)  # 去掉 Godot 的 -<md5> 后缀
            # 1) 无损原始 .fontdata（Godot RSCC 压缩资源容器，可被 Godot 重新导入）
            dest_raw = os.path.join(fdir, base + ".fontdata")
            with open(dest_raw, "wb") as f:
                f.write(raw)
            # 2) 尽力抽出可读 ttf/woff2 字节（best-effort，可能不是完整字体）
            body, kind = slice_font(raw)
            dest_font = os.path.join(fdir, base + "." + kind)
            with open(dest_font, "wb") as f:
                f.write(body)
            items.append({"src": e["path"], "out_raw": "fonts/" + base + ".fontdata",
                          "out_font": "fonts/" + base + "." + kind,
                          "raw_size": len(raw), "sliced_size": len(body), "sliced_kind": kind})
            print(f"  font {base}  raw {len(raw)}B  sliced {kind} {len(body)}B")
        print(f"字体: {len(items)}")
        manifest["fonts"] = {"count": len(items), "files": items,
                             "note": ("每个字体存两份：<名>.fontdata=无损原始(Godot RSCC 压缩资源容器,可用 Godot 重新导入得到标准 ttf/woff2)；"
                                      "<名>.ttf/.woff2=best-effort 切出的字体字节(可能只是子集)。"
                                      "PSV vita2d 需 .ttf。native 现有 assets/font.ttf(3.9MB 中文字体)已可用作基底,字体非阻塞项。")}

    # ---------- 场景结构 ----------
    if a.scenes:
        sdir = os.path.join(a.out, "scenes")
        os.makedirs(sdir, exist_ok=True)
        items = []
        for e in p.entries:
            if not (e["path"].endswith(".scn") or e["path"].endswith(".tscn")):
                continue
            if not any(k in e["path"] for k in SCENE_KEYS):
                continue
            raw = p.read(e)
            # .tscn 是文本（直接可读）；.scn 是二进制 RSRC（抽可读串）
            if e["path"].endswith(".tscn"):
                strs = ascii_strings(raw)
            else:
                strs = ascii_strings(raw)
            name = e["path"].rsplit("/", 1)[-1]
            name = re.sub(r"\.(scn|tscn)$", "", name)
            ext = e["path"].rsplit(".", 1)[-1]
            with open(os.path.join(sdir, name + "." + ext), "wb") as f:
                f.write(raw)
            j = {"src": e["path"], "size": len(raw), "format": ext,
                 "node_or_prop_strings": strs,
                 "note": (".tscn=Godot 文本场景(可直接读节点树/锚点/动作)；.scn=同格式二进制 RSRC。"
                          "目标平台据此重建节点树与动作。")}
            with open(os.path.join(sdir, name + ".json"), "w", encoding="utf-8") as f:
                json.dump(j, f, ensure_ascii=False, indent=1)
            items.append({"src": e["path"], "out": "scenes/" + name + ".json",
                          "size": len(raw), "format": ext, "n_strings": len(strs)})
        print(f"场景: {len(items)}")
        manifest["scenes"] = {"count": len(items), "files": items}

    # ---------- 前院花园(Frontlawn)地图/关卡配置 ----------
    if a.maps:
        mdir = os.path.join(a.out, "config")
        os.makedirs(mdir, exist_ok=True)
        items = []
        for e in p.entries:
            if not e["path"].endswith(".tres"):
                continue
            if "Frontlawn" not in e["path"] and "Map" not in e["path"]:
                continue
            raw = p.read(e)
            txt = raw.decode("utf-8", "replace")
            if not txt.lstrip().startswith("["):  # 非 gd_resource 文本
                continue
            name = e["path"].rsplit("/", 1)[-1]
            with open(os.path.join(mdir, name), "w", encoding="utf-8") as f:
                f.write(txt)
            items.append({"src": e["path"], "out": "config/" + name, "size": len(raw)})
        print(f"地图配置: {len(items)}")
        manifest["config"] = {"count": len(items), "files": items,
                              "note": "Frontlawn=经典前院花园。Config/Map 下的 .tres 是关卡/地图配置（文本 gd_resource）。"}

    with open(os.path.join(a.out, "manifest.json"), "w", encoding="utf-8") as f:
        json.dump(manifest, f, ensure_ascii=False, indent=1)
    print("\n完成 →", a.out)


if __name__ == "__main__":
    main()
