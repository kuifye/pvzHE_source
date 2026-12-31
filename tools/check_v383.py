#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v383: 冻结/黄油/冰封期间蹦极僵尸整段状态机停表（与计时自爆共用 entry 快照）。"""
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
read = lambda rel: (ROOT / rel).read_text(encoding='utf-8')
BH = read('native/src/battle/battle_zombie_bungee.h')
BC = read('native/src/battle/battle_zombie_bungee.c')
ZC = read('native/src/battle/battle_zombies.c')
HOST = read('tools/host_probe/check_zombie_bungee_host.py')

def chk(cond, msg):
    print(('PASS ' if cond else 'FAIL ') + msg)
    assert cond, msg

chk('int control_held);' in BH, '蹦极 tick 头文件新增 control_held 参数')
chk('int battle_zombie_bungee_tick(const BattleZombieBungeeContext *ctx, Zombie *z, float dt,\n                              int control_held)' in BC,
    '蹦极 tick 实现接收 control_held')
chk('if (control_held) return 1;' in BC, '受控期间直接返回 1（仍独占本帧、保持钉位）')
chk(BC.index('if (control_held) return 1;') < BC.index('z->bungi_t += dt;'),
    '停表判定在 bungi_t 累加之前')
chk(BC.index('if (control_held) return 1;') < BC.index('z->anim += dt;'),
    '动画时钟同样停表')
chk(BC.index('if (control_held) return 1;') < BC.index('switch (z->bungi_state)'),
    '停表时不进入 Drop/Wait/HypnoHold/Grab/Rise 状态机')
chk(BC.index('z->row = z->bungi_row;') < BC.index('if (control_held) return 1;'),
    '受控时仍钉住目标格坐标')
chk(BC.index('if (z->hypno && z->bungi_state != 3') < BC.index('if (control_held) return 1;'),
    '受控时魅惑接管仍优先处理')
chk('const int control_held_on_entry =\n        z->freeze > 0.0f || z->butter || z->seal_t > 0.0f;' in ZC,
    '冻结/黄油/冰封入口快照统一命名 control_held_on_entry')
chk('static int zombie_try_precontrol_exclusive(BattleZombiesContext *ctx, Zombie *z,\n                                           float dt, int control_held_on_entry)' in ZC,
    'precontrol 接收统一受控快照')
chk('if (zombie_try_bungee(ctx, z, dt, control_held_on_entry)) return 1;' in ZC,
    '蹦极拿到与引信同一份受控快照')
chk('if (zombie_try_selfdestruct(ctx, z, dt, control_held_on_entry)) return 1;' in ZC,
    '计时自爆继续拿同一份快照（同名复用）')
chk('static int zombie_try_bungee(BattleZombiesContext *ctx, Zombie *z, float dt,\n                             int control_held)' in ZC,
    'zombie_try_bungee 签名传递 control_held')
chk('return battle_zombie_bungee_tick(&bungi, z, dt, control_held);' in ZC,
    '蹦极入口把 control_held 透传给状态机')
chk('fuse_held_on_entry' not in ZC, '旧名 fuse_held_on_entry 已清理（不留双份命名债）')
chk('battle_zombie_bungee_tick(&ctx, a, 2.0f, 1)' in HOST,
    '主机探针新增受控 2 秒不进度的行为用例')
print('v383 bungee control pause: PASS')
