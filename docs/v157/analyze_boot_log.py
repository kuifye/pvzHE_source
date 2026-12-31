#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
PSV 真机日志判据工具（v157）

解析 ux0:data/PVZH/boot.log 的周期日志，按 render_bench 档位切段，
输出「100/200/300 档到底发生了什么」以及下一步该调什么。

用法：
    python analyze_boot_log.py boot.log
    python analyze_boot_log.py boot.log --out report.md
    python analyze_boot_log.py boot.log --json out.json
    python analyze_boot_log.py --selftest        # 用合成日志自检

重要口径：
- cache 行里绝大多数计数器是**自初始化起的累计值**，必须取相邻窗口差值，
  直接看绝对值没有意义。phases / perf 行是每 120 帧窗口的 avg/max，可直接用。
- load_max_us / pressure_wait_max_us / retire_wait_max_us 是**历史峰值**，
  不会随窗口回落，所以只用来判断量级，不用来算窗口增量。
- 图鉴压测（F/G = 200/300）是**纯渲染**，不创建战斗实体：
  alive_zombies / spawn_drops 恒为 0，ZVS 也不走战斗 entity 绑定路径。
  它能验证「页供给 + drawcall + 帧时间」，不能验证「池容量 + 全池扫描」。
  真实无尽关卡的日志才有 alive_zombies > 0，那份数据才是 320 池的验收依据。
"""
from __future__ import annotations

import argparse
import json
import re
import statistics
import sys
from dataclasses import dataclass, field
from pathlib import Path

# 与源码保持一致的编译期初值；改过宏就在这里同步
PREPARE_BUDGET_US = 5000
CACHE_BUDGET_MB = 64
FRAME_BUDGET_US = 16667          # 60fps
WARMUP_WINDOWS = 2               # 切档瞬间的页加载风暴不作为稳态

# 累计计数器：取相邻窗口差值
CUMULATIVE = [
    "hits", "misses", "evictions", "header_reads", "decode_attempts",
    "lookup_steps", "load_us", "retire_wait_us", "pressure_wait_us",
    "prepare_frames", "prepare_pages", "prepare_budget_stops",
    "request_evicted", "request_expired", "zvs_failures", "spawn_drops",
    "zombie_draws", "plant_draws", "texture_switches",
]
# 历史峰值/瞬时值：不取差值
INSTANT = [
    "resident_est", "peak_est", "load_max_us", "retire_wait_max_us",
    "pressure_wait_max_us", "pending_est", "prepare_max_pages", "alive_zombies",
]
# 日志字段名 -> 统一字段名
ALIAS = {
    "resident_bytes": "resident_est",   # 老版本日志
    "peak_bytes": "peak_est",
    "budget_stops": "prepare_budget_stops",
    "req_evicted": "request_evicted",
    "req_expired": "request_expired",
    "retire_wait_us": "retire_wait_us",
}


def parse_kv(line: str) -> dict:
    out = {}
    for k, v in re.findall(r"([A-Za-z_][A-Za-z0-9_]*)=(-?\d+)", line):
        key = ALIAS.get(k, k)
        out[key] = int(v)
    return out


@dataclass
class Window:
    perf: dict = field(default_factory=dict)
    phases: dict = field(default_factory=dict)
    cache: dict = field(default_factory=dict)
    draws: dict = field(default_factory=dict)

    def merged(self) -> dict:
        d = {}
        d.update(self.perf)
        d.update(self.phases)
        d.update(self.cache)
        d.update(self.draws)
        return d


@dataclass
class Segment:
    label: str
    case: str = "-"
    entities: int = 0
    windows: list = field(default_factory=list)


def parse_log(text: str) -> list[Segment]:
    segments: list[Segment] = []
    cur = Segment(label="unlabeled")
    win = Window()
    seen_any = False

    for raw in text.splitlines():
        line = raw.strip()
        m = re.search(r"render_bench case=([A-G]) entities=(\d+)", line)
        if m:
            # 上一个 segment 收尾（把未闭合窗口也收进去）
            if win.merged():
                cur.windows.append(win)
            if cur.windows or cur.case != "-":
                segments.append(cur)
            cur = Segment(label=f"case {m.group(1)} / {m.group(2)} 只",
                          case=m.group(1), entities=int(m.group(2)))
            win = Window()
            seen_any = True
            continue
        if line.startswith("render_bench exit"):
            if win.merged():
                cur.windows.append(win)
            if cur.windows:
                segments.append(cur)
            cur = Segment(label="unlabeled")
            win = Window()
            continue
        if line.startswith("perf "):
            if win.merged():
                cur.windows.append(win)
                win = Window()
            win.perf = parse_kv(line)
        elif line.startswith("phases "):
            win.phases = parse_kv(line)
        elif line.startswith("cache "):
            win.cache = parse_kv(line)
        elif line.startswith("sprite_draws "):
            win.draws = parse_kv(line)
        else:
            continue
        seen_any = True

    if win.merged():
        cur.windows.append(win)
    if cur.windows:
        segments.append(cur)
    return [s for s in segments if s.windows] if seen_any else []


def deltas(w0: Window, w1: Window) -> dict:
    a, b = w0.merged(), w1.merged()
    out = {}
    for k in CUMULATIVE:
        if k in a and k in b:
            out[k] = max(0, b[k] - a[k])       # 计数器回绕/重启时按 0 处理
    for k in INSTANT:
        if k in b:
            out[k] = b[k]
    # phases / perf 的窗口值直接取后一个窗口
    for k in ("work_avg_us", "work_max_us", "update_avg_us", "update_max_us",
              "prepare_avg_us", "prepare_max_us", "draw_submit_avg_us",
              "draw_submit_max_us", "frames", "span_ms", "png_load", "png_fail"):
        if k in b:
            out[k] = b[k]
    return out


def summarize(seg: Segment) -> dict:
    ws = seg.windows[WARMUP_WINDOWS:] if len(seg.windows) > WARMUP_WINDOWS + 1 else seg.windows
    pairs = [deltas(seg.windows[i], seg.windows[i + 1])
             for i in range(len(seg.windows) - 1)]
    # 只保留稳态窗口的差值（跳过 warmup）
    pairs = pairs[WARMUP_WINDOWS:] if len(pairs) > WARMUP_WINDOWS + 1 else pairs
    if not pairs:
        # 只有一个窗口：把累计值当快照，标注不可用
        return {"windows": len(seg.windows), "single_window": True,
                "snapshot": seg.windows[-1].merged()}

    def agg(key, fn):
        vals = [p[key] for p in pairs if key in p]
        return fn(vals) if vals else None

    s = {
        "windows": len(seg.windows),
        "steady_windows": len(pairs),
        "single_window": False,
        "work_max_us": agg("work_max_us", max),
        "work_avg_us": agg("work_avg_us", statistics.mean),
        "update_avg_us": agg("update_avg_us", statistics.mean),
        "update_max_us": agg("update_max_us", max),
        "prepare_max_us": agg("prepare_max_us", max),
        "prepare_avg_us": agg("prepare_avg_us", statistics.mean),
        "draw_submit_max_us": agg("draw_submit_max_us", max),
        "load_max_us": agg("load_max_us", max),
        "pressure_wait_max_us": agg("pressure_wait_max_us", max),
        "retire_wait_max_us": agg("retire_wait_max_us", max),
        "peak_est": agg("peak_est", max),
        "resident_est": agg("resident_est", statistics.mean),
        "pending_est": agg("pending_est", max),
        "prepare_max_pages": agg("prepare_max_pages", max),
        "alive_zombies": agg("alive_zombies", max),
        "spawn_drops": agg("spawn_drops", sum),
        "zvs_failures": agg("zvs_failures", sum),
        "evictions": agg("evictions", sum),
        "misses": agg("misses", sum),
        "hits": agg("hits", sum),
        "request_evicted": agg("request_evicted", sum),
        "request_expired": agg("request_expired", sum),
        "budget_stops": agg("prepare_budget_stops", sum),
        "prepare_pages": agg("prepare_pages", sum),
        "prepare_frames": agg("prepare_frames", sum),
        "load_us": agg("load_us", sum),
        "zombie_draws": agg("zombie_draws", sum),
        "texture_switches": agg("texture_switches", sum),
    }
    if s.get("spawn_drops") is None:
        s["spawn_drops"] = 0
    if s.get("zvs_failures") is None:
        s["zvs_failures"] = 0
    return s


def verdict(s: dict, seg: Segment) -> list[tuple[str, str, str]]:
    """返回 (等级, 结论, 建议)。等级: OK / WARN / BAD / INFO"""
    if s.get("single_window"):
        return [("INFO", "只有 1 个日志窗口，无法取差分",
                 "每个档位至少稳定跑 4 个 120 帧窗口（约 8 秒）再切档")]
    out = []
    g = lambda k: s.get(k)

    # --- 正确性红线 ---
    if (g("zvs_failures") or 0) > 0:
        out.append(("BAD", f"zvs_failures={g('zvs_failures')}：有僵尸拿不到自己的快照槽",
                    "正确性事故，优先于任何性能调整；查 set_entity 的 slot/generation 接线"))
    else:
        out.append(("OK", "zvs_failures=0：快照身份链路正常", ""))

    if (g("spawn_drops") or 0) > 0:
        out.append(("BAD", f"spawn_drops={g('spawn_drops')}：这一档有僵尸没进战场",
                    "320 池不足以覆盖该规模，或 lifetime 初始化失败；先看 alive_zombies 峰值"))
    elif (g("alive_zombies") or 0) > 0:
        out.append(("OK", f"spawn_drops=0，alive_zombies 峰值 {g('alive_zombies')}：池容量够",
                    "若峰值已接近 320，仍建议留档观察下一波叠加"))
    else:
        out.append(("INFO", "alive_zombies 恒为 0：这是纯渲染压测（图鉴 F/G），不是战斗场景",
                    "池容量 / 全池扫描必须用真实无尽关卡日志验收"))

    # --- 时间预算方向（最容易调反的一项） ---
    pmax, lmax, stops = g("prepare_max_us"), g("load_max_us"), g("budget_stops")
    if pmax and lmax:
        if pmax > PREPARE_BUDGET_US * 1.4 and lmax >= pmax * 0.55:
            out.append(("BAD", f"prepare_max_us={pmax} 明显超预算，load_max_us={lmax} 贴近它：单页解码打爆帧",
                        f"应【调低】PNG_PREPARE_BUDGET_US（让每帧少开页），不要调高；"
                        f"第一页同步解码无法中断，必要时降到 {max(1000, PREPARE_BUDGET_US // 2)}us 试试"))
        elif (stops or 0) > 0 and pmax <= PREPARE_BUDGET_US * 1.15:
            out.append(("WARN", f"budget_stops={stops}、prepare_max_us={pmax} 贴着预算：供给吞吐不足",
                        "可考虑【上调】预算或提高每帧页数上限（有帧时间余量时）"))
        else:
            out.append(("OK", f"prepare_max_us={pmax} / load_max_us={lmax} / budget_stops={stops}：预算区间合理",
                        "保持 5ms 初值，等更多档位对照"))

    # --- 回收 / GPU 等待 ---
    pw, rw = g("pressure_wait_max_us"), g("retire_wait_max_us")
    if pw and pw > 4000:
        out.append(("WARN", f"pressure_wait_max_us={pw}：驱逐时 GPU 等待偏长",
                    "缓存预算或纹理回收策略偏紧；先看 peak_est 是否逼近 64MB"))
    if rw and rw > 4000:
        out.append(("WARN", f"retire_wait_max_us={rw}：纹理回收等待偏长",
                    "与解码慢区分开：这是 GPU 侧回收阻塞，调解码预算无效"))

    # --- 缓存预算 ---
    peak = g("peak_est")
    if peak:
        mb = peak / (1024 * 1024)
        if mb > CACHE_BUDGET_MB * 0.92:
            out.append(("WARN", f"peak_est={mb:.1f}MB 逼近 {CACHE_BUDGET_MB}MB 预算",
                        "预算偏紧；但先别上调 VRAM 占用，结合 evictions 与帧时间一起判断"))
        elif mb < CACHE_BUDGET_MB * 0.45:
            out.append(("INFO", f"peak_est={mb:.1f}MB，活跃工作集远小于预算",
                        "说明 15364 页不会同时驻留；不必动素材，也不必急着扩预算"))
        else:
            out.append(("OK", f"peak_est={mb:.1f}MB，工作集在预算内", ""))

    ev, hits = g("evictions"), g("hits")
    if ev is not None and hits:
        ratio = ev / max(1, hits)
        if ratio > 0.05:
            out.append(("WARN", f"evictions/hits={ratio:.3f}：页颠簸明显",
                        "先修供给调度与预算标定，不要先改素材格式"))

    # --- 队列 ---
    if (g("request_evicted") or 0) > 0:
        out.append(("WARN", f"request_evicted={g('request_evicted')}：1024 队列仍被挤爆",
                    "看 request_expired 是否同步偏高；若是，老化窗口或档位切换风暴所致"))
    else:
        out.append(("OK", "request_evicted=0：队列容量够", ""))

    # --- 帧时间 / CPU ---
    wmax = g("work_max_us")
    if wmax:
        if wmax > FRAME_BUDGET_US:
            out.append(("BAD", f"work_max_us={wmax} 超过 60fps 帧预算 {FRAME_BUDGET_US}us：确定掉帧",
                        "结合 update_avg_us 与 draw_submit_max_us 区分 CPU 全池扫描 / GPU 提交"))
        elif wmax > FRAME_BUDGET_US * 0.8:
            out.append(("WARN", f"work_max_us={wmax} 已用掉 80% 帧预算", "余量不大，谨慎上调任何预算"))
        else:
            out.append(("OK", f"work_max_us={wmax} 在帧预算内", ""))

    upd = g("update_avg_us")
    if upd and upd > 4000:
        out.append(("WARN", f"update_avg_us={upd}：CPU 全池扫描成本高",
                    "这才是上阶段 D 空间索引的依据；A/B 类共 27 处循环可索引，见方案文档"))

    return out


def fmt(v):
    return "-" if v is None else (f"{v:.1f}" if isinstance(v, float) else str(v))


def render_report(segments: list[Segment]) -> str:
    L = ["# PSV 真机日志判据报告", "",
         f"> 由 `analyze_boot_log.py` 生成。预算初值：prepare={PREPARE_BUDGET_US}us / "
         f"cache={CACHE_BUDGET_MB}MB / frame={FRAME_BUDGET_US}us（60fps）。", "",
         "> 口径提醒：图鉴压测 F/G 是纯渲染，`alive_zombies` 恒为 0，"
         "只能验收页供给与 drawcall；池容量与全池扫描必须用真实无尽关卡日志。", ""]

    L += ["## 档位汇总", "",
          "| 档位 | 稳态窗口 | alive峰值 | spawn_drops | zvs_failures | work_max | prepare_max | load_max | peak_est(MB) | budget_stops | evictions |",
          "|---|---|---|---|---|---|---|---|---|---|---|"]
    for seg in segments:
        s = summarize(seg)
        if s.get("single_window"):
            L.append(f"| {seg.label} | 1(不足) | - | - | - | - | - | - | - | - | - |")
            continue
        peak = s.get("peak_est")
        peak_mb = f"{peak/1024/1024:.1f}" if peak else "-"
        L.append("| {} | {} | {} | {} | {} | {} | {} | {} | {} | {} | {} |".format(
            seg.label, s.get("steady_windows"), fmt(s.get("alive_zombies")),
            fmt(s.get("spawn_drops")), fmt(s.get("zvs_failures")),
            fmt(s.get("work_max_us")), fmt(s.get("prepare_max_us")),
            fmt(s.get("load_max_us")), peak_mb,
            fmt(s.get("budget_stops")), fmt(s.get("evictions"))))
    L.append("")

    L += ["## 判据与建议", ""]
    icon = {"OK": "✅", "WARN": "⚠️", "BAD": "❌", "INFO": "ℹ️"}
    for seg in segments:
        s = summarize(seg)
        L += [f"### {seg.label}", ""]
        for level, msg, advice in verdict(s, seg):
            L.append(f"- {icon.get(level,'')} **[{level}]** {msg}")
            if advice:
                L.append(f"  - → {advice}")
        L.append("")

    L += ["## 决策顺序（别跳步）", "",
          "1. `zvs_failures > 0` → 先修正确性，性能结论一律作废。",
          "2. `spawn_drops > 0` → 池容量不够，320 需复核（且必须来自真实战斗日志）。",
          "3. `prepare_max_us` 明显超预算且贴近 `load_max_us` → **调低**预算少开页；"
          "`budget_stops` 高但 `prepare_max_us` 贴预算 → 才考虑**上调**。",
          "4. `peak_est` / `evictions` / `pressure_wait_max_us` 一起看，决定缓存预算。",
          "5. `update_avg_us` 高且随 N 超线性增长 → 才启动阶段 D 空间索引。",
          "6. `draw_submit_max_us` 与 `texture_switches` 高 → 才考虑阶段 E 图集合批"
          "（且必须保留前后遮挡顺序，只合并连续且状态兼容的命令）。",
          "7. 阶段 C（重烘焙 / 降素材质量）**冻结**，以上任何结果都不构成动素材的理由，"
          "需事先单独取得同意。", ""]
    return "\n".join(L)


SELFTEST_LOG = """render_bench case=E entities=100 fixed_step_hz=60
  perf frames=120 span_ms=2000 work_avg_us=9000 work_max_us=12000 png_load=3 png_fail=0
  phases update_avg_us=3000 update_max_us=4000 prepare_avg_us=2000 prepare_max_us=5200 draw_submit_avg_us=4000 draw_submit_max_us=6000
  cache hits=1000 misses=50 evictions=10 header_reads=50 decode_attempts=50 lookup_steps=100 resident_est=30000000 peak_est=31000000 load_us=50000 load_max_us=4300 retire_wait_us=1000 retire_wait_max_us=800 pressure_wait_us=2000 pressure_wait_max_us=900 pending_est=0 prepare_frames=120 prepare_pages=300 prepare_max_pages=6 budget_stops=20 req_evicted=0 req_expired=2 zvs_failures=0 spawn_drops=0 alive_zombies=0
  sprite_draws zombie=12000 plant=500 animation_texture_transitions=2000 (ignores other draws)
  perf frames=120 span_ms=2000 work_avg_us=9100 work_max_us=12500 png_load=2 png_fail=0
  phases update_avg_us=3100 update_max_us=4100 prepare_avg_us=2100 prepare_max_us=5300 draw_submit_avg_us=4100 draw_submit_max_us=6100
  cache hits=2000 misses=80 evictions=18 header_reads=80 decode_attempts=80 lookup_steps=180 resident_est=30500000 peak_est=31500000 load_us=95000 load_max_us=4400 retire_wait_us=2100 retire_wait_max_us=850 pressure_wait_us=4100 pressure_wait_max_us=950 pending_est=0 prepare_frames=240 prepare_pages=610 prepare_max_pages=6 budget_stops=45 req_evicted=0 req_expired=4 zvs_failures=0 spawn_drops=0 alive_zombies=0
  sprite_draws zombie=24000 plant=1000 animation_texture_transitions=4000 (ignores other draws)
  perf frames=120 span_ms=2000 work_avg_us=9200 work_max_us=12600 png_load=1 png_fail=0
  phases update_avg_us=3200 update_max_us=4200 prepare_avg_us=2200 prepare_max_us=5400 draw_submit_avg_us=4200 draw_submit_max_us=6200
  cache hits=3000 misses=110 evictions=25 header_reads=110 decode_attempts=110 lookup_steps=260 resident_est=30800000 peak_est=31800000 load_us=140000 load_max_us=4500 retire_wait_us=3200 retire_wait_max_us=900 pressure_wait_us=6200 pressure_wait_max_us=1000 pending_est=0 prepare_frames=360 prepare_pages=920 prepare_max_pages=7 budget_stops=70 req_evicted=0 req_expired=6 zvs_failures=0 spawn_drops=0 alive_zombies=0
  sprite_draws zombie=36000 plant=1500 animation_texture_transitions=6000 (ignores other draws)
render_bench case=G entities=300 fixed_step_hz=60
  perf frames=120 span_ms=2000 work_avg_us=15000 work_max_us=19000 png_load=20 png_fail=0
  phases update_avg_us=7000 update_max_us=9000 prepare_avg_us=4500 prepare_max_us=13000 draw_submit_avg_us=8000 draw_submit_max_us=11000
  cache hits=500 misses=900 evictions=300 header_reads=900 decode_attempts=900 lookup_steps=900 resident_est=62000000 peak_est=63000000 load_us=400000 load_max_us=12000 retire_wait_us=9000 retire_wait_max_us=6000 pressure_wait_us=15000 pressure_wait_max_us=5000 pending_est=0 prepare_frames=120 prepare_pages=200 prepare_max_pages=2 budget_stops=110 req_evicted=40 req_expired=30 zvs_failures=3 spawn_drops=0 alive_zombies=0
  sprite_draws zombie=30000 plant=500 animation_texture_transitions=9000 (ignores other draws)
  perf frames=120 span_ms=2000 work_avg_us=15200 work_max_us=19500 png_load=15 png_fail=0
  phases update_avg_us=7100 update_max_us=9200 prepare_avg_us=4600 prepare_max_us=13500 draw_submit_avg_us=8100 draw_submit_max_us=11200
  cache hits=900 misses=1500 evictions=520 header_reads=1500 decode_attempts=1500 lookup_steps=1500 resident_est=62500000 peak_est=63500000 load_us=760000 load_max_us=12500 retire_wait_us=18000 retire_wait_max_us=6500 pressure_wait_us=30000 pressure_wait_max_us=5500 pending_est=0 prepare_frames=240 prepare_pages=390 prepare_max_pages=2 budget_stops=210 req_evicted=90 req_expired=60 zvs_failures=5 spawn_drops=0 alive_zombies=0
  sprite_draws zombie=60000 plant=1000 animation_texture_transitions=18000 (ignores other draws)
  perf frames=120 span_ms=2000 work_avg_us=15300 work_max_us=19600 png_load=12 png_fail=0
  phases update_avg_us=7200 update_max_us=9300 prepare_avg_us=4700 prepare_max_us=13800 draw_submit_avg_us=8200 draw_submit_max_us=11300
  cache hits=1300 misses=2100 evictions=740 header_reads=2100 decode_attempts=2100 lookup_steps=2100 resident_est=62800000 peak_est=63800000 load_us=1120000 load_max_us=12800 retire_wait_us=27000 retire_wait_max_us=6800 pressure_wait_us=45000 pressure_wait_max_us=5800 pending_est=0 prepare_frames=360 prepare_pages=580 prepare_max_pages=2 budget_stops=310 req_evicted=140 req_expired=90 zvs_failures=7 spawn_drops=0 alive_zombies=0
  sprite_draws zombie=90000 plant=1500 animation_texture_transitions=27000 (ignores other draws)
"""


def main() -> int:
    ap = argparse.ArgumentParser(description="PSV boot.log 三档压测判据工具")
    ap.add_argument("log", nargs="?", help="boot.log 路径；- 表示 stdin")
    ap.add_argument("--out", help="把 markdown 报告写到文件")
    ap.add_argument("--json", dest="json_out", help="把结构化结果写到 JSON")
    ap.add_argument("--selftest", action="store_true", help="用合成日志自检")
    a = ap.parse_args()

    if a.selftest:
        text = SELFTEST_LOG
        print("[selftest] using synthetic log")
    elif not a.log:
        ap.error("需要 boot.log 路径，或用 --selftest")
    elif a.log == "-":
        text = sys.stdin.read()
    else:
        p = Path(a.log)
        if not p.exists():
            print(f"找不到文件: {p}", file=sys.stderr)
            return 2
        text = p.read_text(encoding="utf-8", errors="replace")

    # 兼容 UTF-16 / BOM 的 Windows 拷贝
    if text.startswith("\ufeff"):
        text = text.lstrip("\ufeff")

    segments = parse_log(text)
    if not segments:
        print("没有解析到任何日志窗口（期望 perf / phases / cache / sprite_draws 行）", file=sys.stderr)
        return 2

    report = render_report(segments)
    if a.out:
        Path(a.out).write_text(report, encoding="utf-8")
        print(f"报告已写入 {a.out}")
    else:
        print(report)

    if a.json_out:
        payload = []
        for seg in segments:
            s = summarize(seg)
            payload.append({"label": seg.label, "case": seg.case,
                            "entities": seg.entities,
                            "summary": {k: v for k, v in s.items()},
                            "verdicts": [{"level": l, "message": m, "advice": adv}
                                         for l, m, adv in verdict(s, seg)]})
        Path(a.json_out).write_text(json.dumps(payload, ensure_ascii=False, indent=2),
                                    encoding="utf-8")
        print(f"结构化结果已写入 {a.json_out}")

    if a.selftest:
        # 断言：合成日志的 G 档必须命中 BAD 级判据
        all_verdicts = [v for seg in segments for v in verdict(summarize(seg), seg)]
        levels = {v[0] for v in all_verdicts}
        assert "BAD" in levels, "selftest: 期望 G 档触发 BAD"
        assert any("zvs_failures" in v[1] for v in all_verdicts), "selftest: 期望检测到 zvs_failures"
        assert any("调低" in v[2] for v in all_verdicts), "selftest: 期望给出调低预算的建议"
        print("[selftest] OK：分档、差分、红线判据、预算方向判据均生效")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
