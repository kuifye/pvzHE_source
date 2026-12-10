#!/usr/bin/env python3
"""把音效预先解码成裸 PCM，打成一个常驻内存的 blob + 一张表。

为什么离线解码而不是运行时硬解 MP3：
  - 音效只有几十毫秒到几秒，运行时硬解要为每一路开一个 SceAudiodec 实例，
    8 路并发就是 8 个解码器 + 8 套码流缓冲，内存和出错面都大得多；
  - MP3 一帧 24ms，点击/啃食这类高频音会明显"肉"；
  - 解码成 PCM 后混音只是整数加法和饱和，没有 I/O、没有解码、没有延迟，
    音频线程不会被磁盘抖动影响（这一版的目标是"稳定"，性能后面再谈）。

输出：
  native/assets/game/audio/sfx_pcm/sfx.pcm     全 s16le / 48000 / 单声道，首尾对齐
  native/src/audio/sfx_pcm_table.h             名字 -> (offset, frames, cooldown)

体积：本批 80 个约 12MB。想瘦身就改 RESIDENT 列表，重跑本脚本即可（幂等）。
"""
from __future__ import annotations

import argparse
import json
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'native/assets/game/audio/sfx')
OUT_BIN = os.path.join(ROOT, 'native/assets/game/audio/sfx_pcm/sfx.pcm')
OUT_HDR = os.path.join(ROOT, 'native/src/audio/sfx_pcm_table.h')
RATE = 48000

# 常驻音效清单。挑选原则：
#   1) 行为层批量挂点会用到的（发射/命中/啃食/死亡/种植/铲除/收集/波次/割草机）
#   2) 各僵尸的专属音（报纸、海豚、蹦极、巨人、舞王…）
#   3) 高频短音优先；长且罕见的（Dancer 8.3s、AwardLightFill 6.4s）暂不常驻
# v124 失败演出（TowerDefenseZombieWon.LevelFail）：ZombieWon 取自
# Asset/Audio/BGM/ZombieWon.ogg；CrazyDaveScream 在 AudioResource.json 里指向
# AudioStreamRandomizer（uid://xa331u64glfe），实际只播 CrazyDaveScream1 / 2
# 两之一，不带后缀的那个 2.78s 长音并不参与。注意本串用 .split()，不能写注释。
# v162：Portal 取自 Asset/Audio/Sfx/Effect/Portal/Portal.ogg（已离线转 mp3）。
# 原作 TowerDefensePortal.ChangePosAsync 每次开门 / 自动换位都 AudioPlay("Portal")，
# Init() 里 ChangePos(isInit: true) 同样会播，所以必须进常驻表。
# v246：1-5 戴夫教程逐句配音。原作 Asset/Config/Npc/Talk/Level1_5/Level1_5Talk.json
# 每句自带 Audio 字段，值是 AudioStreamRandomizer 的逻辑名 CrazyDaveShort /
# CrazyDaveLong / CrazyDaveExtralong / CrazyDaveCrazy，实际文件是 <base>1..3。
# 先只加本关用得到的四条（前三句 Short 变体 + 结束语 Extralong1），约 +0.6MB。
RESIDENT = """
Basketball Bonk BigChomp Chomp Chomp2 Gulp LimbsPop Yuck Chompsoft
ProjectileThrow0 ProjectileThrow1 ProjectileHit SplatNormal0 SplatNormal1 SplatNormal2
PlasticHit ShieldHit ShieldHit2 Fume MelonImpact FireHit Frozen Ignite Ignite2 Stab Swing Spike Magnet Blover
SquasHmm SquasHmm2 CobLaunch HydraulicShort
Bowling BowlingImpact
ButtonPress PacketPick Shovel ShovelDeny ShovelDig Plant PlantWater Pause
2XSpeedOn 2XSpeedDown ShopOpen ShopClose CoinPick CoinFall Diamond Sun0 Sun1 Sun2 Sun3 SlotMachine
Prize Gift PlantfoodPickUp PlantfoodApply PlantfoodArm PlantfoodDrop
Mower WaveBegin WaveHuge WaveHugeBegin WaveFinal ReadySetPlants
DoomShroom ExplodeDoomShroom ExplodeCherrybomb ExplodeJalapeno MineExplosion ReverseExplosion FireworkExplosion
GraveBusterChomp GravestoneRumble DirtRise VaseBreaking
BalloonInflate BalloonPop BungeeScream BungeeScream2 Polevault
ZombieEnteringWater
DolphinAppears DolphinBeforeJumping NewspaperRarrgh NewspaperRip
GargantuarThump GargantuarDeath Dancer JackSurprise JackInTheBox Skeleton Imp
Zamboni ZamboniExplosion
ZombieMordenGroans0 ZombieMordenGroans1 ZombieMordenGroans2 ZombieMordenGroans3 ZombieMordenGroans4 ZombieMordenGroans5
ZombieWon CrazyDaveScream1 CrazyDaveScream2
CrazyDaveShort1 CrazyDaveShort2 CrazyDaveShort3 CrazyDaveExtralong1
Portal Floop Grow
""".split()

# 每种音的重复抑制窗口（毫秒）。太短会叠成糊音，太长会显得没反应。
COOLDOWN = {
    'Chomp': 320, 'Chomp2': 320, 'Chompsoft': 320, 'BigChomp': 380, 'Gulp': 380,
    'LimbsPop': 60, 'SplatNormal0': 45, 'SplatNormal1': 45, 'SplatNormal2': 45,
    'Bonk': 45, 'ProjectileThrow0': 70, 'ProjectileThrow1': 70, 'ProjectileHit': 50,
    'ButtonPress': 50, 'PacketPick': 90, 'Shovel': 70, 'ShovelDig': 70, 'ShovelDeny': 200,
    'Plant': 60, 'CoinPick': 60, 'CoinFall': 90, 'Diamond': 200, 'Prize': 200, 'Gift': 200,
    'Sun0': 60, 'Sun1': 60, 'Sun2': 60, 'Sun3': 60,
    'WaveBegin': 1500, 'WaveHuge': 1500, 'WaveFinal': 1500,
    'Mower': 400, 'Pause': 250, '2XSpeedOn': 250, '2XSpeedDown': 250,
    'Bowling': 150, 'BowlingImpact': 45,
    'ShopOpen': 200, 'ShopClose': 200,
    'DoomShroom': 300, 'ExplodeCherrybomb': 300, 'ExplodeJalapeno': 300,
    'MineExplosion': 200, 'ReverseExplosion': 200, 'FireworkExplosion': 300,
    'ExplodeDoomShroom': 300,
    'Portal': 400,   # v162：多对门同一帧换位时只让第一声出来，不叠成糊音
    'NewspaperRip': 300, 'NewspaperRarrgh': 900,
    # v193：一局里可能同时有多只僵尸踏进水里，200ms 内只让第一声出来
    'ZombieEnteringWater': 200,
    'ZombieMordenGroans0': 800, 'ZombieMordenGroans1': 800,
    'ZombieMordenGroans2': 800, 'ZombieMordenGroans3': 800,
    'ZombieMordenGroans4': 800, 'ZombieMordenGroans5': 800,
}
DEFAULT_CD = 50

# 逻辑名 -> 实际文件名。sfx_table.json 里 files 只有一个且不等于逻辑名时
# 说明这是个别名（音频注册表里有 3 组），解码时要用 files[0]。
ALIAS_FILE = {}
for _k, _v in json.load(open(os.path.join(ROOT, 'assets-src/audio/sfx_table.json'),
                            encoding='utf-8')).items():
    _f = _v.get('files') or []
    if len(_f) == 1 and _f[0] != _k:
        ALIAS_FILE[_k] = _f[0]


def decode(name: str, tmp: str) -> bytes | None:
    src = os.path.join(SRC, name + '.mp3')
    if not os.path.exists(src):
        alt = ALIAS_FILE.get(name)
        if not alt:
            return None
        src = os.path.join(SRC, alt + '.mp3')   # 别名：借用同音频另一逻辑名的文件
        if not os.path.exists(src):
            return None
    r = subprocess.run(
        ['ffmpeg', '-v', 'error', '-y', '-i', src,
         '-f', 's16le', '-acodec', 'pcm_s16le', '-ac', '1', '-ar', str(RATE), tmp],
        capture_output=True)
    if r.returncode != 0:
        print('  [fail] %s: %s' % (name, r.stderr.decode('utf-8', 'replace')[:120]))
        return None
    with open(tmp, 'rb') as f:
        return f.read()


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument('--list', help='逗号分隔的名字，覆盖默认常驻清单')
    ap.add_argument('--out-bin', default=OUT_BIN)
    ap.add_argument('--out-hdr', default=OUT_HDR)
    args = ap.parse_args()

    names = args.list.split(',') if args.list else RESIDENT
    names = sorted(set(n.strip() for n in names if n.strip()))

    os.makedirs(os.path.dirname(args.out_bin), exist_ok=True)
    os.makedirs(os.path.dirname(args.out_hdr), exist_ok=True)
    tmp = os.path.join(os.path.dirname(args.out_bin), '.tmp.raw')

    blob = bytearray()
    rows = []
    missing = []
    for i, name in enumerate(names):
        pcm = decode(name, tmp)
        if pcm is None:
            missing.append(name)
            continue
        if len(pcm) % 4:                      # 对齐到 2 个样本，方便 int32 访问
            pcm += b'\x00' * (4 - len(pcm) % 4)
        rows.append((name, len(blob), len(pcm) // 2))
        blob += pcm
        if (i + 1) % 20 == 0:
            print('  解码 %d/%d ...' % (i + 1, len(names)))

    if os.path.exists(tmp):
        os.remove(tmp)

    with open(args.out_bin, 'wb') as f:
        f.write(blob)

    rows.sort()
    with open(args.out_hdr, 'w', encoding='utf-8', newline='\n') as f:
        f.write('/* sfx_pcm_table.h —— 生成物，勿手改\n'
                ' * 来源：tools/gen_sfx_pcm.py（把 mp3 音效离线解码成常驻 PCM）\n'
                ' * 格式：sfx.pcm 为 s16le / 48000 / 单声道，按下面的 offset 取 frames 帧。\n'
                ' */\n')
        f.write('#ifndef SFX_PCM_TABLE_H\n#define SFX_PCM_TABLE_H\n\n#include <stdint.h>\n\n')
        f.write('typedef struct {\n'
                '\tconst char *name;\n'
                '\tuint32_t    off;      /* 样本偏移（帧，不是字节） */\n'
                '\tuint32_t    frames;\n'
                '\tuint16_t    cooldown_ms;\n'
                '} SfxPcmEntry;\n\n')
        f.write('#define SFX_PCM_COUNT %du\n' % len(rows))
        f.write('#define SFX_PCM_BYTES %du\n' % len(blob))
        f.write('#define SFX_PCM_RATE  %du\n\n' % RATE)
        f.write('static const SfxPcmEntry SFX_PCM_TABLE[SFX_PCM_COUNT] = {\n')
        for name, off_bytes, frames in rows:
            f.write('\t{ "%s", %du, %du, %du },\n'
                    % (name, off_bytes // 2, frames, COOLDOWN.get(name, DEFAULT_CD)))
        f.write('};\n\n#endif\n')

    total_ms = sum(r[2] for r in rows) * 1000 // RATE
    print('常驻音效 %d 个，PCM %.2f MB / %.1f 秒'
          % (len(rows), len(blob) / 1048576.0, total_ms / 1000.0))
    print('  ->', os.path.relpath(args.out_bin, ROOT))
    print('  ->', os.path.relpath(args.out_hdr, ROOT))
    if missing:
        print('  缺失（源 mp3 不存在，已跳过）%d 个: %s' % (len(missing), ', '.join(missing)))
    return 0


if __name__ == '__main__':
    sys.exit(main())
