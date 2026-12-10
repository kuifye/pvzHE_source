"""从现有僵尸定义和 Packet 映射生成待核实的外观基础清单。

生成完整的 zombie_visual_profile.c；人工规则在下方明确登记，不修改战斗代码。
"""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
CURATED = {
    # 身体资源、手部模式、护甲、叠加资源、叠加片段、胡子默认值。
    # 这是初始外观配置，动态状态和具体图层仍需验证。
    'ZombieNormal': ('ZombieNormal', 'NORMAL', '', '', '', 0),
    'ZombieNormalCone': ('ZombieNormal', 'NORMAL', 'cone', '', '', 0),
    'ZombieNormalBucket': ('ZombieNormal', 'NORMAL', 'bucket', '', '', 0),
    'ZombieNormalScreendoor': ('ZombieNormal', 'SCREENDOOR', 'screendoor', '', '', 0),
    'ZombieFlag': ('ZombieNormal', 'FLAG', '', 'ZombieFlagpole', 'Idle', 0),
    'ZombieGargantuar': ('ZombieGargantuar', 'CUSTOM', '', '', '', -1),
}


def quoted(value):
    if not value:
        return 'NULL'
    if not re.fullmatch(r'[A-Za-z0-9_]+', value):
        raise ValueError(f'不支持的映射名称: {value!r}')
    return '"' + value + '"'


def main():
    source = (ROOT/'native/src/orig/td_zombie.h').read_text(encoding='utf-8')
    source = source[source.index('TD_ZOMBIE_DEFS[]'):source.index('#define TD_ZOMBIE_DEF_COUNT')]
    names = re.findall(r'\{\s*"(Zombie[^"\n]+)"\s*,', source)
    packet = (ROOT/'native/src/orig/td_packet.h').read_text(encoding='utf-8')
    rows = re.findall(r'\{\s*"([^"]+)",\s*"([^"]*)",\s*"([^"]*)",\s*"([^"]*)",\s*(\d+)\s*\}', packet)
    mapping = {row[0]: row for row in rows}
    if not names or len(names) != len(set(names)) or len(rows) != len(mapping):
        raise ValueError('僵尸定义为空或存在重复 ID')
    missing = set(names) - mapping.keys()
    if missing or not CURATED.keys() <= set(names):
        raise ValueError(f'变体映射或人工配置缺失: {sorted(missing | (CURATED.keys() - set(names)))}')
    lines = ['/* 自动生成：tools/pvztool/animation/gen_zombie_visual_profiles.py。\n',
             ' * 要更新人工外观，请编辑生成器中的 CURATED，再运行生成命令。\n',
             ' * FROM_PACKET 条目仅保留现有映射，具体图层和状态待核实。 */\n',
             '#include "zombie_visual_profile.h"\n#include <stddef.h>\n#include <string.h>\n\n',
             'static const ZombieVisualProfile profiles[] = {\n']
    for name in names:
        _, body, armor, plant, kind = mapping[name]
        if name in CURATED:
            body, hands, armor, overlay, clip, mustache = CURATED[name]
            lines.append(f'    {{{quoted(name)}, {quoted(body)}, ZOMBIE_HANDS_{hands}, '
                         f'{quoted(armor)}, {quoted(overlay)}, {quoted(clip)}, {mustache}, '
                         f'{quoted(plant)}, {int(kind)}, ZOMBIE_VISUAL_CURATED}},\n')
        else:
            lines.append(f'    {{{quoted(name)}, {quoted(body)}, ZOMBIE_HANDS_UNVERIFIED, '
                         f'{quoted(armor)}, NULL, NULL, -1, {quoted(plant)}, {int(kind)}, '
                         'ZOMBIE_VISUAL_FROM_PACKET},\n')
    lines.append('};\n\nconst ZombieVisualProfile *zombie_visual_profile_find(const char *variant_id)\n'
                 '{\n    if (!variant_id) return NULL;\n'
                 '    for (size_t i = 0; i < sizeof(profiles) / sizeof(profiles[0]); ++i)\n'
                 '        if (!strcmp(profiles[i].variant_id, variant_id)) return &profiles[i];\n'
                 '    return NULL;\n}\n')
    out = ROOT/'native/src/animation/zombie_visual_profile.c'
    out.write_text(''.join(lines), encoding='utf-8', newline='\n')
    print(f'{out}: {len(names)} 个变体（{len(CURATED)} 条人工配置，{len(names)-len(CURATED)} 条待核实）')


if __name__ == '__main__':
    main()
