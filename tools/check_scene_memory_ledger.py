#!/usr/bin/env python3
"""Audit T39 boot.log plus optional grass pressure summary.log files.

Only checks captured data. No hardware pass is inferred from missing samples.
Exit 1 for an invalid or missing ledger/partition. Drift is reported, not
automatically labeled a leak. All units printed below are MiB unless noted.
"""
import argparse
import sys
from collections import defaultdict
from pathlib import Path

def parse(line):
    parts = line.strip().split()
    return (parts[0], dict(x.split("=", 1) for x in parts[1:] if "=" in x)) if parts else ("", {})

def num(row, field):
    return int(row[field])

def mib(value):
    return f"{value / 1048576:.2f}"

def audit(lines):
    samples, errors, current = [], [], None
    for line in lines:
        typ, row = parse(line)
        if typ == "MEMORY_LEDGER":
            current = (row, {}, {})
            samples.append(current)
        elif typ in ("MEMORY_LEDGER_GROUP", "MEMORY_LEDGER_SCENE"):
            if current is None or (row.get("phase"), row.get("scene")) != (current[0].get("phase"), current[0].get("scene")):
                errors.append("orphan or mismatched ledger group")
                continue
            key = "owner" if typ.endswith("GROUP") else "owner_scene"
            target = current[1] if key == "owner" else current[2]
            if row[key] in target:
                errors.append(f"duplicate {key} {row[key]}")
            target[row[key]] = row
    if not samples:
        errors.append("no MEMORY_LEDGER records")
    for i, (row, groups, scenes) in enumerate(samples):
        for total, field in (("confirmed_cdram","cdram"), ("confirmed_user_gpu","user_gpu"), ("estimated_bytes","estimated_bytes"), ("textures","textures")):
            if num(row,total) != sum(num(g,field) for g in groups.values()):
                errors.append(f"sample {i} {row.get('phase')} partition mismatch {total}")
            if sum(num(g,field) for g in scenes.values()) > int(groups.get("scene",{}).get(field,0)):
                errors.append(f"sample {i} per-scene subset exceeds scene owner {field}")
        if num(row,"overflow"):
            errors.append(f"sample {i} registry overflow={row['overflow']}")
        if row["phase"] in ("boot_released","steady30") and int(groups.get("boot",{}).get("textures",0)):
            errors.append(f"sample {i} startup texture still live")
    return samples, errors

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("boot_log", type=Path, nargs="?")
    p.add_argument("summaries", type=Path, nargs="*")
    args = p.parse_args()
    if args.boot_log is None:
        print(__doc__)
        return 0
    samples, errors = audit(args.boot_log.read_text(encoding="utf-8", errors="replace").splitlines())
    print(f"ledger snapshots={len(samples)}")
    steady = defaultdict(list)
    print("phase scene level freeCDRAM freeUSER mappedCDRAM mappedOtherGPU estimate fonts")
    for row, groups, _ in samples:
        if row["phase"] in ("pre_vita2d","post_vita2d","boot_released","steady30"):
            print(row["phase"],row["scene"],row["level"],*[mib(num(row,k)) for k in ("cdram_free","user_free","confirmed_cdram","confirmed_user_gpu","estimated_bytes")],row["fonts"])
        if row["phase"] == "steady30" and row["kernel_valid"] == "1":
            steady[(row["scene"],row["level"])].append(row)
    print("same-scene/level steady30 drift (not a leak verdict):")
    for key, records in sorted(steady.items()):
        if len(records)>1:
            print(key,"samples",len(records),"freeCDRAM change",mib(num(records[-1],"cdram_free")-num(records[0],"cdram_free")),"freeUSER change",mib(num(records[-1],"user_free")-num(records[0],"user_free")))
    for path in args.summaries:
        stages = defaultdict(dict)
        for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
            typ, row = parse(line)
            if typ in ("SUMMARY", "SUMMARY_MEMORY","SUMMARY_LEDGER","SUMMARY_LOAD_SCHEDULER"):
                stages[int(row["stage"])][typ] = row
        print(path, "captured stages", len(stages))
        print("stage samples p95_ms p99_ms missing evict_bytes evict_slots overrun_pages cdram_MiB other_gpu_MiB")
        for stage, g in sorted(stages.items()):
            a,b,c=(g.get(k,{}) for k in ("SUMMARY","SUMMARY_LEDGER","SUMMARY_LOAD_SCHEDULER"))
            if not all((a,b,c,g.get("SUMMARY_MEMORY"))):
                print(stage,"INCOMPLETE")
                continue
            print(stage,a["samples"],float(a["p95_upper_us"])/1000,float(a["p99_upper_us"])/1000,a["missing_frames"],b["evict_bytes"],b["evict_slots"],c["single_page_overruns"],mib(num(b,"confirmed_cdram")),mib(num(b,"confirmed_user_gpu")))
    for error in errors:
        print("ERROR:",error)
    print("Ledger consistency:", "FAIL" if errors else "PASS (observed records only)")
    return int(bool(errors))

if __name__ == "__main__":
    raise SystemExit(main())
