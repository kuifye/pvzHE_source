#!/usr/bin/env python3
"""Source-level guard: time-limited hypnotize effects obey real buff immunity.

This complements, but does NOT replace, gameplay integration or an original
C# mechanic comparison. Created ally zombies deliberately bypass this rule.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
BATTLE = ROOT / "native/src/battle"
plants = (BATTLE / "battle_plants.c").read_text(encoding="utf-8")
zombies = (BATTLE / "battle_zombies.c").read_text(encoding="utf-8")
battle = (BATTLE / "battle.c").read_text(encoding="utf-8")

# Garlic on-bite: must not arm a timed hypno that never actually took effect.
assert "if (!was_hypno && z->hypno) z->hypno_t = HYPNO_GARLIC_SEC;" in zombies

# Cupid: leave projectile recovery outside immunity check (still penetrates),
# while both the camp flip and short lifetime happen only for eligible targets.
at = battle.index('!strcmp(TD_PROJECTILES[b->ptype].name, "Cupid")')
end = battle.index("if (fire_pea) fire_pea_after_hit(", at)
cupid = battle[at:end]
gate = cupid.index("if (!zombie_buff_immune(z, TD_BUF_HYPNOSES))")
hypno = cupid.index("zombie_hypnotize(z);")
timer = cupid.index("z->hypno_t = HYPNO_CUPID_SEC;")
restore = cupid.index("b->used = 1;")
assert gate < hypno < timer < restore, "Cupid immunity/penetration order regressed"
assert cupid[timer:restore].count("}") == 1, "b->used restore must be outside gate"

# The spore's priority ranking and target selection must BOTH skip immune units.
mote = (BATTLE / "battle_plant_mote_target.c").read_text(encoding="utf-8")
start = mote.index("float top_hp = -1.0f;")
end = mote.index("return zt;", start)
spore = mote[start:end]
assert spore.count("zombie_buff_immune(q, TD_BUF_HYPNOSES)") == 2
assert "if (is_hypno && zombie_buff_immune(q, TD_BUF_HYPNOSES))" in spore
assert "if (is_hypno && battle_plant_kelp_is_undragable(q))" in spore

# Ally spawns are already created for the plant camp; they must inherit camp
# even for zombie types that resist enemy-imposed Hypnoses Buff.
summon = (BATTLE / "battle_plant_summon.c").read_text(encoding="utf-8")
assert "battle_plant_summon_ally_type(" in summon
assert "zombie_hypnotize(z);" in summon

print("Timed hypnosis immunity and ally-spawn source contracts PASS")
