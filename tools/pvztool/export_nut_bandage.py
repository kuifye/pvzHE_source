"""Export source-verified Damage1 thresholds for currently ported nut plants."""
import argparse
from pathlib import Path
from plant_table import parse_plants
from pvztool.animation import anime_extract as a


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--pck', default=a.DEFAULT_PCK)
    parser.add_argument('--plants', default='native/src/orig/td_plant.h')
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    pack = a.Pck(args.pck)
    rows = []
    for plant in parse_plants(args.plants):
        if not plant['physiqueTypeFlags'] & 1:
            continue
        stages = a.damage_point_cfgs(pack, plant['name'][5:])
        # Some resources use the full Plant-prefixed name, notably pumpkin
        # protection layers; do not infer their thresholds from another plant.
        if 'Damage0' not in stages or 'Damage1' not in stages:
            stages = a.damage_point_cfgs(pack, plant['name'])
        zero, one = stages.get('Damage0'), stages.get('Damage1')
        if not zero or not one or zero['percentage'] != 1.0:
            continue
        threshold = one['percentage']
        if not isinstance(threshold, (float, int)) or not 0 < threshold < 1:
            continue
        rows.append((plant['name'], threshold))
    lines = ['/* Generated from original DamagePoint resources; do not edit. */',
             'typedef struct { const char *name; float threshold; } NutBandageThreshold;',
             'static const NutBandageThreshold NUT_BANDAGE_THRESHOLDS[] = {']
    lines += ['    {"%s", %.10ff},' % row for row in rows]
    lines.append('};')
    args.output.write_text('\n'.join(lines)+'\n', encoding='utf-8')
    print('verified thresholds:', len(rows))


if __name__ == '__main__':
    main()
