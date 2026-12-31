# -*- coding: utf-8 -*-
"""v400：挑战系列奖励前置 + 后续关卡隐藏（静态锁）。
断言：
  A1 别名表 16 条且方向正确（高冰果反向 3_1->3_2）
  A2 发放/解锁/图鉴三处读口统一走别名
  B1 VISIBLE_SERIES 保留关与预期一致
  B2 生成表一个字没动（无 v400 标记）
  C1 旧的 13 张断供卡（v288 副作用）不在此轮回供
"""
import io, re, sys

R = '/mnt/nas/project/pvzHE_psv/'
A = io.open(R + 'native/src/app.c', encoding='utf-8', newline='').read()
L = io.open(R + 'native/src/orig/td_challenge_levels.h', encoding='utf-8', newline='').read()

fails = []
def chk(cond, msg):
    print(('PASS ' if cond else 'FAIL ') + msg)
    if not cond:
        fails.append(msg)

ALIAS = [
    ('Challenge_Level3_1', 'Challenge_Level3_2'),
    ('Challenge_Level5_3', 'Challenge_Level5_1'),
    ('Challenge_Level6_3', 'Challenge_Level6_1'),
    ('Challenge_Level8_3', 'Challenge_Level8_1'),
    ('Challenge_Level10_3', 'Challenge_Level10_2'),
    ('Challenge_Level11_3', 'Challenge_Level11_1'),
    ('Challenge_Level14_3', 'Challenge_Level14_1'),
    ('Challenge_Level15_3', 'Challenge_Level15_1'),
    ('Challenge_Level16_3', 'Challenge_Level16_1'),
    ('Challenge_Level18_3', 'Challenge_Level18_1'),
    ('Challenge_Level_Diamond1_6', 'Challenge_Level_Diamond1_1'),
    ('Challenge_Level_Diamond2_6', 'Challenge_Level_Diamond2_1'),
    ('Challenge_Level_Diamond3_6', 'Challenge_Level_Diamond3_1'),
    ('Challenge_Level_Diamond8_6', 'Challenge_Level_Diamond8_2'),
    ('Challenge_Level_Diamond9_6', 'Challenge_Level_Diamond9_1'),
    ('Challenge_Level_Diamond12_6', 'Challenge_Level_Diamond12_1'),
]
KEEP = [
    ('Challenge_Level3_', ('Challenge_Level3_1', 'Challenge_Level3_2')),
    ('Challenge_Level4_', ('Challenge_Level4_1', 'Challenge_Level4_2', 'Challenge_Level4_3')),
    ('Challenge_Level5_', ('Challenge_Level5_1',)),
    ('Challenge_Level6_', ('Challenge_Level6_1',)),
    ('Challenge_Level8_', ('Challenge_Level8_1',)),
    ('Challenge_Level10_', ('Challenge_Level10_2',)),
    ('Challenge_Level11_', ('Challenge_Level11_1',)),
    ('Challenge_Level14_', ('Challenge_Level14_1',)),
    ('Challenge_Level15_', ('Challenge_Level15_1',)),
    ('Challenge_Level16_', ('Challenge_Level16_1',)),
    ('Challenge_Level18_', ('Challenge_Level18_1',)),
    ('Challenge_Level_Diamond1_', ('Challenge_Level_Diamond1_1',)),
    ('Challenge_Level_Diamond2_', ('Challenge_Level_Diamond2_1',)),
    ('Challenge_Level_Diamond3_', ('Challenge_Level_Diamond3_1',)),
    ('Challenge_Level_Diamond8_', ('Challenge_Level_Diamond8_2',)),
    ('Challenge_Level_Diamond9_', ('Challenge_Level_Diamond9_1',)),
    ('Challenge_Level_Diamond12_', ('Challenge_Level_Diamond12_1',)),
]

i = A.index('CHALLENGE_REWARD_ALIAS[] = {')
seg = A[i:A.index('};', i)]
rows = re.findall(r'\{ "(Challenge_Level[\w]*)",\s*"(Challenge_Level[\w]*)" \}', seg)
chk(sorted(rows) == sorted(ALIAS), 'A1 别名表 16 条且方向正确')
chk('app_challenge_reward_grant_level(CHALLENGE_REWARDS[i].level)' in A, 'A2a 发放走 grant_level')
chk('app_challenge_reward_done(CHALLENGE_REWARDS[i].level)' in A, 'A2b 解锁走 reward_done')
chk('app_normal_reward_level(app_challenge_reward_grant_level(' in A, 'A2c 图鉴走 grant_level')

hb = A[A.index('static int challenge_level_hidden(int index)'):]
hb = hb[:hb.index('\n}')]
i = hb.index('VISIBLE_SERIES[] = {')
seg = hb[i:hb.index('};', i)]
rows = re.findall(r'\{ "(Challenge_Level\w*_)",\s*\{([^}]*)\}', seg)
got = {}
for p, cells in rows:
    got[p] = tuple(re.findall(r'"(Challenge_Level\w*)"', cells))
chk(got == {p: k for p, k in KEEP}, 'B1 VISIBLE_SERIES 保留关一致（%d 条系列）' % len(got))
chk('v400' not in L, 'B2 生成表未手改')
orphan_done = ('Challenge_Level12_1', 'Challenge_Level13_1', 'Challenge_Level17_1',
               'Challenge_Level_Diamond4_1', 'Challenge_Level_Diamond5_1',
               'Challenge_Level_Diamond6_1', 'Challenge_Level_Diamond10_1',
               'Challenge_Level_Diamond11_1', 'Challenge_Level_Diamond13_1',
               'Challenge_Level_Diamond14_1')
chk(not any(d in A[i:i + len(seg)] for d in orphan_done),
    'C1 13 张断供卡的系列未被本轮放出（别名表隔离）')

print('%d/%d' % (8 - len(fails), 8))
sys.exit(1 if fails else 0)
