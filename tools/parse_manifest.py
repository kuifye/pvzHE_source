"""Compatibility entry; implementation: pvztool.formats.parse_manifest."""
import sys
if __name__ == '__main__':
    import runpy
    runpy.run_module('pvztool.formats.parse_manifest', run_name='__main__')
else:
    from importlib import import_module
    sys.modules[__name__] = import_module('pvztool.formats.parse_manifest')
