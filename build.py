"""
build.py -- build libsoftfp.a without CMake.

    python build.py [-j N] [--clean]      -> build/python/libsoftfp/libsoftfp.a

The build kit comes from the submodule deps/tc32-common
(git submodule update --init), or from the directory in the environment
variable TC32_COMMON_DIR. A parent project's build.py imports this file and
calls library() with its own paths.
"""
import os
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent


def library(root, deps):
    """libsoftfp's build description. root is this repository and deps maps
    each dependency's name to its checkout; both relative to the directory
    the build runs in."""
    import tc32build
    j = tc32build.join
    return dict(name='libsoftfp', archive='libsoftfp.a',
                sources=[j(root, 'src/*.c')],
                includes=[j(root, 'include')],
                public_includes=[j(root, 'include')])


if __name__ == '__main__':
    common = Path(os.environ.get('TC32_COMMON_DIR') or HERE / 'deps' / 'tc32-common')
    if not (common / 'tools' / 'tc32build.py').exists():
        raise SystemExit('%s is empty: run `git submodule update --init`.' % common)
    sys.path.insert(0, str(common / 'tools'))
    import tc32build
    sys.exit(tc32build.library_main(HERE, library('.', {}), __doc__))
