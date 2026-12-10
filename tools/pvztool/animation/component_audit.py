"""Read-only audit of exported Animate frame/slice data before native playback.
This does not bake frames, change production assets, or certify visual parity.
"""
import argparse
from collections import Counter
import hashlib
import json
import math
from pathlib import Path
import re
from pvztool.paths import ROOT, default_pck
from pvztool.formats.pck_tool import Pck
from pvztool.formats.godot_res4 import Parser
from .anime_extract import GlobalAtlasManifest, DEFAULT_MANIFEST, find_char_res, get_clips


def unpack_dict(value):
    value = value.get('__dict__', value) if isinstance(value, dict) else {}
    return {key.strip('"'): item for key, item in value.items()}


def audit_props(props, rects, pages):
    frames = props['frameMax']
    fps = props['frameRate']
    if not isinstance(frames, int) or frames <= 0 or not math.isfinite(fps) or fps <= 0:
        raise ValueError('Invalid frame count or rate')
    offsets, counts = props['frameOffsets'], props['frameCounts']
    if len(offsets) != frames or len(counts) != frames:
        raise ValueError('Frame index length mismatch')
    slices = len(props['sliceMediaIds'])
    for key in ('sliceLayerIds', 'sliceDrawOrders', 'sliceFlags', 'sliceAlpha', 'sliceKeys'):
        if len(props[key]) != slices:
            raise ValueError('Slice array length mismatch: ' + key)
    transforms = props['sliceTransforms']
    if len(transforms) != slices * 6 or not all(math.isfinite(x) for x in transforms):
        raise ValueError('Incomplete or non-finite transform array')
    if not all(math.isfinite(x) for x in props['sliceAlpha']):
        raise ValueError('Non-finite slice alpha')
    for offset, count in zip(offsets, counts):
        if not isinstance(offset, int) or not isinstance(count, int) or offset < 0 or count < 0 or offset + count > slices:
            raise ValueError('Frame slice range out of bounds')
    if len(rects) != len(pages) or any(len(r) != 4 or not all(math.isfinite(x) for x in r) for r in rects):
        raise ValueError('Invalid resolved atlas mapping')
    clips = get_clips(props)
    for name, (start, end) in clips.items():
        if not 0 <= start <= end < frames:
            raise ValueError('Clip range out of bounds: ' + name)
    events = props.get('events', [[] for _ in range(frames)])
    if len(events) != frames:
        raise ValueError('Event frame count mismatch')
    event_rows = []
    for frame, values in enumerate(events):
        for value in values:
            item = unpack_dict(value)
            event_rows.append({'frame': frame, 'command': item.get('Command'), 'argument': item.get('Argument')})
    ids = props['sliceMediaIds']
    valid_media = sorted({i for i in ids if isinstance(i, int) and 0 <= i < len(rects)})
    degenerate = sum(abs(transforms[i] * transforms[i+3] - transforms[i+1] * transforms[i+2]) < 1e-9
                     for i in range(0, len(transforms), 6))
    alpha = props['sliceAlpha']
    return {
        'frames': frames, 'fps': fps, 'slices': slices,
        'slices_per_frame': {'min': min(counts), 'max': max(counts), 'mean': sum(counts)/frames},
        'clips': {name: {'first': span[0], 'last_inclusive': span[1], 'frames': span[1]-span[0]+1}
                  for name, span in clips.items()},
        'events': event_rows,
        'atlas': {'resolved_media': len(rects), 'referenced_media': len(valid_media),
                  'referenced_pages': sorted({pages[i] for i in valid_media}),
                  'crop_rgba_bytes_upper_estimate': sum(math.ceil(max(0,rects[i][2])) * math.ceil(max(0,rects[i][3])) * 4 for i in valid_media)},
        'slice_flags_histogram': dict(sorted(Counter(str(x) for x in props['sliceFlags']).items())),
        'layers': unpack_dict(props.get('layerDictionary')),
        'media_names': unpack_dict(props.get('mediaDictionary')),
        'edge_cases': {'invalid_media_references': sum(not isinstance(i,int) or not 0 <= i < len(rects) for i in ids),
                       'degenerate_transforms': degenerate,
                       'alpha_outside_unit_range': sum(not 0 <= x <= 1 for x in alpha)},
        'raster_composite_reference': props.get('rasterCompositeData'),
        'extra_media_replace_paths': props.get('extraMediaReplaceTexturePaths', []),
        'policy': {'draw_sort_in_existing_extractor': ['layer_id','draw_order'],
                   'atlas_page_is_not_draw_order': True, 'slice_flags_not_used_as_visibility': True,
                   'clip_looping': 'selected by gameplay; do not infer from clip range',
                   'matrix': ['a','b','c','d','tx','ty'],
                   'coordinates': 'source stage units; preserve before placement adaptation',
                   'clip_range_interpretation': 'existing PNG extractor assumes inclusive end; compare original runtime before native implementation'},
    }


def resolve_entry(pck, path):
    path = path.removeprefix('res://')
    entry = pck.find(path)
    if entry:
        return entry
    remap = pck.find(path + '.remap')
    if remap:
        match = re.search(r'path="([^"]+)"', pck.read(remap).decode('utf-8'))
        if match:
            return pck.find(match.group(1).removeprefix('res://'))
    return None


def inspect_character(pck, name):
    entry = find_char_res(pck, name)
    if entry is None:
        raise ValueError('Character Animate resource missing: ' + name)
    raw = pck.read(entry)
    parser = Parser(raw)
    parser.open()
    _, props = parser.read_main()
    manifest_entry = pck.find(DEFAULT_MANIFEST)
    if manifest_entry is None:
        raise ValueError('Global atlas manifest missing; resource-local rects are not a substitute')
    manifest_raw = pck.read(manifest_entry)
    manifest = GlobalAtlasManifest(manifest_raw.decode('utf-8'))
    resolved = manifest.resolve(props.get('animeFile'))
    if resolved is None:
        raise ValueError('Character is not present in global atlas mapping')
    _, _, rects, pages = resolved
    report = audit_props(props, rects, pages)
    references = []
    for external in parser.ext_resources:
        if external['type'] == 'Script':
            continue
        found = resolve_entry(pck, external['path'])
        row = {'path': external['path'], 'resolved': found is not None}
        if found:
            content = pck.read(found)
            row.update({'package_path': found['path'], 'sha256': hashlib.sha256(content).hexdigest(), 'bytes': len(content)})
            if 'RasterCompositeData' in external['path']:
                composite_parser = Parser(content)
                composite_parser.open()
                _, composite = composite_parser.read_main()
                row['raster_composite'] = {
                    key: composite.get(key) for key in ('tileSize','origin','columns','variantFrameStride','ignoredMediaReplaceMask')}
                row['raster_composite']['layerVisibilitySignatures_decimal'] = [str(value) for value in composite.get('layerVisibilitySignatures', [])]
                row['raster_composite']['clip_tiles_raw'] = unpack_dict(composite.get('clipTiles'))
                row['raster_dependencies'] = [item for item in composite_parser.ext_resources if item['type'] != 'Script']
        references.append(row)
    report.update({'schema': 1, 'character': name,
                   'source': {'package_path': entry['path'], 'sha256': hashlib.sha256(raw).hexdigest(),
                              'anime_file': props.get('animeFile'),
                              'global_manifest_sha256': hashlib.sha256(manifest_raw).hexdigest()},
                   'referenced_resources': references,
                   'scope': 'structure and source metadata only; raster composite semantics, pixels and PSV cost remain unverified'})
    return report


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('name')
    ap.add_argument('--pck', type=Path, default=default_pck())
    ap.add_argument('--out', type=Path, required=True)
    args = ap.parse_args(argv)
    if not re.fullmatch(r'[A-Za-z0-9_]+', args.name):
        ap.error('Invalid character name')
    out = args.out.resolve()
    for name in ('native','tools','archive','research','resources','PVZ_Hybrid'):
        protected = (ROOT/name).resolve()
        if out == protected or out.is_relative_to(protected):
            ap.error('Use a separate audit output directory under work/')
    pck = Pck(str(args.pck))
    try:
        report = inspect_character(pck, args.name)
    finally:
        pck.f.close()
    out.parent.mkdir(parents=True, exist_ok=True)
    with out.open('x', encoding='utf-8') as stream:
        json.dump(report, stream, ensure_ascii=False, indent=2, allow_nan=False)
        stream.write('\n')
    print('Component audit:', out)

if __name__ == '__main__':
    main()
