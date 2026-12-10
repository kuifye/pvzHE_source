"""One entry point for supported tools; legacy scripts are never auto-run."""
import argparse
import importlib
import runpy
import sys
from pathlib import Path
from .paths import ROOT, TOOLS

STAGES = {
    'extract': 'anime_extract',
    'bake': 'bake_zombie_sprites',
    'catalog': 'gen_zombie_clip_catalog',
    'audit': 'audit_animation_pipeline',
    'preview': 'preview_zombie_animation',
    'component-audit': 'component_audit',
}
def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    if len(argv) >= 2 and argv[0] == 'animation' and argv[1] in STAGES:
        module = 'pvztool.animation.' + STAGES[argv[1]]
        sys.argv = ['pvz animation ' + argv[1], *argv[2:]]
        runpy.run_module(module, run_name='__main__')
        return 0
    ap = argparse.ArgumentParser(description=__doc__)
    sub = ap.add_subparsers(dest='command', required=True)
    animation = sub.add_parser('animation', help='extract / bake / catalog / audit / preview / sample')
    animation.add_argument('stage', choices=[*STAGES, 'sample'])
    animation.add_argument('arguments', nargs=argparse.REMAINDER)
    sub.add_parser('inventory', help='regenerate the static tool catalog without executing scripts')
    research = sub.add_parser('research', help='list probes or run one explicitly')
    research.add_argument('script', nargs='?')
    research.add_argument('arguments', nargs=argparse.REMAINDER)
    args=ap.parse_args(argv)
    if args.command == 'inventory':
        from .inventory import generate
        generate(); return 0
    if args.command == 'animation':
        if args.stage == 'sample':
            from .animation.sample import main as sample
            return sample(args.arguments)
        sys.argv = ['pvz animation ' + args.stage, *args.arguments]
        runpy.run_module('pvztool.animation.' + STAGES[args.stage], run_name='__main__')
        return 0
    directory = ROOT / 'research/scripts'
    if not args.script:
        print('Research only: may write fixed scratch paths; inspect before running.')
        for p in sorted(directory.glob('*.py')): print(p.name)
        return 0
    path = directory / args.script
    if Path(args.script).name != args.script or not path.is_file() or path.suffix != '.py':
        ap.error('Unknown research script; supply a listed filename')
    sys.path.insert(0, str(TOOLS))
    sys.argv=[str(path), *args.arguments]
    runpy.run_path(str(path),run_name='__main__')
    return 0
