"""Resize reviewed normal-body source strips to existing game PNG geometry.

Output is written to a separate directory for inspection. The original game
assets are never overwritten by this command.
"""
import argparse
import json
from pathlib import Path
from PIL import Image
from pvztool.animation.bake_zombie_sprites import resize_strip

Image.MAX_IMAGE_PIXELS = None


def convert(source, original, output, frames):
    with Image.open(original) as old, Image.open(source) as raw:
        if old.width % frames or raw.width % frames:
            raise ValueError(f'frame count mismatch: {source} / {original}')
        result = resize_strip(raw.convert('RGBA'), frames, old.width // frames, old.height)
        output.parent.mkdir(parents=True, exist_ok=True)
        result.save(output)
        if result.size != old.size:
            raise ValueError(f'geometry changed: {output}')


def prepare_reviewed(source, existing, output, character, group):
    """Use the primary body cell for every layer, including old fractional strips.

    Some old armor masters were resized as one long image, so their width is
    not divisible by the frame count. Resizing the whole image again retains
    that error; each new layer must share the primary body's frame canvas.
    """
    if output.resolve()==existing.resolve() or existing.resolve() in output.resolve().parents:
        raise ValueError('Use isolated output')
    if character not in ('ZombieNormal','ZombieFlag','ZombieBobsledMember'):
        raise ValueError('Unsupported reviewed body')
    if group not in ('normal','flag','bobsledmember'):
        raise ValueError('Unsupported review output group')
    manifest=json.loads((source/character/'manifest.json').read_text(encoding='utf-8'))
    records=[]
    def collect(value):
        if isinstance(value,dict):
            if 'strip' in value and 'frames' in value:records.append(value)
            else:
                for child in value.values():collect(child)
    collect(manifest);produced=[]
    for record in records:
        raw_path=source/record['strip'];old=existing/character/raw_path.name
        if not old.is_file():continue
        n=int(record['frames']);base=old.with_name(old.stem.split('__')[0]+'.png')
        with Image.open(base) as body:
            if n<=0 or body.width%n:raise ValueError(f'Invalid primary frame geometry: {base}')
            fw,fh=body.width//n,body.height
        with Image.open(raw_path) as raw:
            result=resize_strip(raw.convert('RGBA'),n,fw,fh)
        dest=output/'zombies'/character/raw_path.name;dest.parent.mkdir(parents=True,exist_ok=True);result.save(dest)
        for start in range(0,n,4):
            result.crop((start*fw,0,min(start+4,n)*fw,fh)).save(dest.with_name(dest.stem+'__part%03d.png'%(start//4)))
        produced.append({'file':raw_path.name,'frames':n,'cell':[fw,fh]})
    if not produced:raise ValueError('No reviewed clips produced')
    (output/'zombies'/character/('rebake_'+group+'_manifest.json')).write_text(json.dumps(produced,indent=2),encoding='utf-8')
    return produced


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--source', required=True, type=Path)
    p.add_argument('--existing-assets', required=True, type=Path)
    p.add_argument('--output', required=True, type=Path)
    p.add_argument('--character',choices=('ZombieNormal','ZombieFlag','ZombieBobsledMember'))
    p.add_argument('--review-group',choices=('normal','flag','bobsledmember'))
    args = p.parse_args()
    if args.output.resolve() == args.existing_assets.resolve():
        raise ValueError('output must be separate from existing assets')
    if args.review_group:
        if not args.character:raise ValueError('--character is required with --review-group')
        prepare_reviewed(args.source,args.existing_assets,args.output,args.character,args.review_group)
        return
    produced = []
    # v140：ZombieFlagScreendoor 是预留组合变体，只有用户真的烘了它才有
    # manifest；缺manifest 时跳过，不阻塞其它三个正式变体的重烘。
    for variant in ('ZombieNormal', 'ZombieFlag', 'ZombieNormalScreendoor',
                    'ZombieFlagScreendoor'):
        manifest_path = args.source / variant / 'manifest.json'
        if not manifest_path.is_file():
            continue
        manifest = json.loads(manifest_path.read_text(encoding='utf-8'))
        for group in ('clips', 'noarm_strips', 'foreground_strips', 'foreground_noarm_strips'):
            for clip, record in manifest.get(group, {}).items():
                suffix = '__noarm' if group in ('noarm_strips', 'foreground_noarm_strips') else ''
                folder = 'ZombieNormal' if variant == 'ZombieNormalScreendoor' else variant
                # 预留组合变体还没有自己的正式 PNG，但画布/帧数与共享的
                # ZombieNormal body 完全一致，拿它当几何基准即可。
                ref = 'ZombieNormal' if variant == 'ZombieFlagScreendoor' else folder
                original = args.existing_assets / ref / f'{ref}_{clip}{suffix}.png'
                if not original.is_file():
                    continue
                ending = '__shield_front' if group in ('foreground_strips', 'foreground_noarm_strips') else '__shield' if variant == 'ZombieNormalScreendoor' else ''
                output = args.output / folder / f'{folder}_{clip}{suffix}{ending}.png'
                convert(args.source / record['strip'], original, output, int(record['frames']))
                produced.append(str(output.relative_to(args.output)))
        if variant in ('ZombieNormal', 'ZombieFlag'):
            for kind, stages in manifest.get('armor_stage_strips', {}).items():
                for stage, clips in stages.items():
                    for clip, record in clips.items():
                        original = args.existing_assets / variant / f'{variant}_{clip}__armor_{kind}.png'
                        if not original.is_file():
                            continue
                        output = args.output / variant / f'{variant}_{clip}__armor_{kind}_stage{stage}.png'
                        convert(args.source / record['strip'], original, output, int(record['frames']))
                        produced.append(str(output.relative_to(args.output)))
    if not produced:
        raise ValueError('no matching existing clips found')
    (args.output / 'manifest.json').write_text(json.dumps(produced, ensure_ascii=False, indent=2), encoding='utf-8')
    print(f'Generated {len(produced)} candidate strips in {args.output}')


if __name__ == '__main__':
    main()
