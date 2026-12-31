#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v334 静态自检：僵尸火炬点燃僵尸弹 + 召唤豌豆僵尸射僵尸弹"""
import io, re, sys
ROOT='native/src/'
FILES={
 'pc':ROOT+'battle/battle_projectile_change.c',
 'ih':ROOT+'battle/battle_internal.h',
 'summon':ROOT+'battle/battle_plant_summon.c',
 'emit':ROOT+'battle/battle_zombie_fire_projectile.c',
 'policy':ROOT+'battle/zombie_fire_policy.h',
}
S={k:io.open(v,encoding='utf-8').read() for k,v in FILES.items()}
failed=[]; total=0
def chk(ok,name):
 global total
 total+=1
 if not ok: failed.append(name)
 print(('PASS ' if ok else 'FAIL ')+name)
def clean(s):
 s=re.sub(r'/\*.*?\*/','',s,flags=re.S)
 s=re.sub(r'//[^\n]*','',s)
 return re.sub(r'"(\\.|[^"\\])*"','""',s)
def bal(s):
 s=clean(s); d=0
 for c in s:
  d+=(c=='{')-(c=='}')
  if d<0: return False
 return d==0

# ---- 1. 点燃规则 ----
pc=clean(S['pc'])
chk('static const PcRule PC_RULES_ZOMBIE_FIRE[] = {' in pc,'僵尸点火规则表存在')
chk('{ "ZombiePea", "WhiteFirePea" }' in S['pc'],'ZombiePea -> WhiteFirePea 映射')
chk('{ "PlantTorchwoodZ",     "Fire",    PC_GROUP_FIRE,    PC_RULES_ZOMBIE_FIRE, 1, 0.0f }' in S['pc'],
    '僵尸火炬登记在点火植物表（复用 Fire group 0）')
chk('{ "WhiteFirePea", 40.0f, 0, 1 }' in S['pc'],'点燃产物 40 伤 + fire 标记')
i=pc.find('if (b->camp != BULLET_CAMP_PLANT &&')
seg=pc[i:i+300]
chk(i>0,'camp 过滤已改为带例外')
chk('pp->rules == PC_RULES_ZOMBIE_FIRE' in seg,'仅僵尸火炬规则表放行僵尸阵营弹')
chk('b->camp == BULLET_CAMP_ZOMBIE' in seg,'放行条件限定 BULLET_CAMP_ZOMBIE')
chk('BULLET_PC_GROUP_COUNT' in S['ih'],'分组上限未改（存档布局不变）')
chk('BULLET_PC_GROUP_COUNT 3' not in S['ih'],'未把分组上限扩到 3')

# ---- 2. 召唤友军标记 ----
ih=clean(S['ih'])
chk('unsigned char fire_zombie_pea;' in ih,'Zombie 新增 fire_zombie_pea 标记')
su=clean(S['summon'])
chk('z->fire_zombie_pea = 0;' in su,'召唤时先清零标记')
chk('TD_ZOMBIE_DEF_COUNT' in su,'用正确的僵尸表数量宏')
chk('ZombieNormalPeaShooterSingle' in S['summon'],'仅豌豆僵尸打标记')
chk('z->plant_summoned_ally = 1;' in su,'友军标记仍在（未改原召唤语义）')
# Python 复算：只有召唤的豌豆僵尸打标记
def mark(name, summoned):
    return 1 if (summoned and name=='ZombieNormalPeaShooterSingle') else 0
chk(mark('ZombieNormalPeaShooterSingle',1)==1,'复算：召唤的豌豆僵尸 -> 标记 1')
chk(mark('ZombieNormalPeaShooterSingle',0)==0,'复算：关卡敌方豌豆僵尸 -> 标记 0')
chk(mark('ZombieNormalGatlingPea',1)==0,'复算：召唤的机枪僵尸 -> 标记 0')

# ---- 3. 发射换弹种 ----
em=clean(S['emit'])
chk('float dmg = d->damage;' in em,'伤害变量从 def 拷贝')
i=em.find('if (z && z->fire_zombie_pea')
seg=em[i:i+250]
chk(i>0,'发射时标记判定存在')
chk('strcmp(d->projectile, "Pea")' in S['emit'],'只对 Pea 弹种覆盖')
chk('battle_zombie_projectile_index("ZombiePea")' in S['emit'],'换成 ZombiePea 弹种')
chk('dmg = 40.0f;' in seg,'伤害提到 40')
chk('b->dmg   = dmg;' in em,'Bullet 用覆盖后的伤害')
chk('b->camp  = ally ? BULLET_CAMP_PLANT : BULLET_CAMP_ZOMBIE;' in em,
    '阵营逻辑未改（友军仍朝右打僵尸）')
pol=clean(S['policy'])
chk('{ "ZombieNormalPeaShooterSingle", "Pea",' in S['policy'],'def 表仍为 Pea（覆盖只在发射时做）')

for k in FILES: chk(bal(S[k]),'括号配平 '+k)

print('\n通过 %d 项，失败 %d 项'%(total-len(failed),len(failed)))
for f in failed: print('  x '+f)
sys.exit(1 if failed else 0)
