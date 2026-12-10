"""Shared defaults; command arguments take precedence over these paths."""
import os
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
TOOLS = ROOT / 'tools'
def default_pck():
    return Path(os.environ.get('PVZ_PCK', ROOT / 'PVZ_Hybrid' / '植物大战僵尸杂交重制版' / '植物大战僵尸杂交版发布版0.30.0.Csharp.pck'))

NATIVE_MODULE_DIRS = ('battle','animation','scenes','platform','rendering','gameplay','debug','audio','zen')

def native_source(name, root=None):
    """Resolve a native basename or an existing path relative to src."""
    base = Path(root) if root is not None else ROOT
    path = Path(name)
    if len(path.parts) > 1:
        return base / 'native/src' / path
    stem = path.name
    if stem.startswith('battle'):
        folder = 'battle'
    elif stem.startswith(('animation_clip','zombie_sprite','zombie_clip','plant_visual')):
        folder = 'animation'
    elif stem.startswith('scene'):
        folder = 'scenes'
    elif stem.startswith('plant_behavior'):
        folder = 'gameplay'
    elif stem.startswith('debug_cheat'):
        folder = 'debug'
    elif stem.startswith('input.'):
        folder = 'platform'
    elif stem.startswith(('render.','ui.')):
        folder = 'rendering'
    else:
        return base / 'native/src' / path
    return base / 'native/src' / folder / path

def native_include_flags(root=None):
    base = (Path(root) if root is not None else ROOT) / 'native/src'
    return ['-I'+str(base), *['-I'+str(base/name) for name in NATIVE_MODULE_DIRS]]
