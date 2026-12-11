# SPDX-License-Identifier: GPL-3.0-only
# 386DX's generate step (core_386dx.cmake GEN_PYTHON runs this file in the firmware's tree, PYTHONPATH=tools):
# tools/build.py generate(), unchanged, with two things of this build's own around tools/prepare_espeak.py:
#   - eSpeak NG 1.52.0 is the submodule cores/espeak-ng (the same revision prepare_espeak.py checks), not a checkout
#     in the firmware's vendor/espeak-ng: prepare() is given the firmware's root with that one path pointing there
#     (nothing is written into either tree but the firmware's ignored build/, as the firmware's own build does)
#   - its native eSpeak build (the data compiler) uses CMake's "Unix Makefiles" instead of Ninja (not needed here),
#     at most 3 jobs
import os
import subprocess
import sys
from pathlib import Path

root = Path.cwd()
espeak = (Path(__file__).resolve().parent / '../../cores/espeak-ng').resolve()


class Root:
    """the firmware's root as prepare() uses it (root / 'part'), with vendor/espeak-ng the submodule"""
    def __init__(self, p):
        self.p = p

    def __truediv__(self, part):
        return espeak if str(part) == 'vendor/espeak-ng' else self.p / part


def run(cmd, *a, **k):
    cmd = list(cmd)
    if len(cmd) > 1 and str(cmd[0]) == 'cmake' and '-G' in cmd:
        i = cmd.index('-G')
        if cmd[i + 1] == 'Ninja':
            cmd[i + 1] = 'Unix Makefiles'
    cmd = ['-j3' if str(c).startswith('-j') else c for c in cmd]
    return subprocess.run(cmd, *a, **k)


import prepare_espeak  # noqa: E402  (tools/, on PYTHONPATH)

_prepare = prepare_espeak.prepare


class _Sub:
    def __getattr__(self, name):
        return run if name == 'run' else getattr(subprocess, name)


prepare_espeak.subprocess = _Sub()
prepare_espeak.prepare = lambda r: _prepare(Root(Path(r)))
import build  # noqa: E402

build.generate()
sys.stdout.flush()
