"""Run the battle extraction host regressions; requires Git and a C11 compiler.
Usage: PYTHONPATH=tools python3 -m pvztool.tests.check_battle_refactor
ASan/UBSan are enabled by each probe. This does not validate rendered pixels.
"""
from importlib import import_module

def check():
    for name in ('damage','projectile','wave','world','plants','zombies','input'):
        import_module('pvztool.tests.check_'+name+'_extraction').check()
    import_module('pvztool.tests.check_render_refactor').check()

if __name__=='__main__':
    check()
