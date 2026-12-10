"""Compatibility entry; implementation: pvztool.animation.gen_zombie_clip_catalog."""
import sys
if __name__ == '__main__':
    import runpy
    runpy.run_module('pvztool.animation.gen_zombie_clip_catalog', run_name='__main__')
else:
    from importlib import import_module
    sys.modules[__name__] = import_module('pvztool.animation.gen_zombie_clip_catalog')
