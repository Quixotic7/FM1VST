# SPDX-License-Identifier: GPL-3.0-only
"""The optimist core's generate step (core_optimist.cmake GEN_PYTHON, run in cores/optimist/fm1base/optimist): what
Optimist's release build does before it compiles (.github/workflows/release.yml: tools/optimist.py package --profile
mots-config --release 0.5, through tools/fm1base.py build), without the JieLi toolchain:

1. the configuration: Optimist's builder (tools/builder/configure.py --profile mots-config --write), the default
   flavour, into build/rfm1-mots-config.config
2. fm1-base's tools/build.py main() as `optimist --rfm1 --release 0.5` (its conf_gen, the identity FM-1_709000500,
   generate(): build/gen and, through the app's gen = gen_optimist.py, build/optgen), with the environment
   tools/fm1base.py env_for gives it: OPTIMIST = Optimist's tree, OPT_CONFIG = that configuration, FM1B_APP_END =
   its MEMORY step's end (LAYOUT 1: 0xCE000). Its own .rfm1 step (build_rfm1: host/rfm1.c) is not run: the glue
   (core_optimist.c) builds plat_host.c itself.
Only header generators run (Optimist's builder writes a text file; fm1-base's generate() and the app's gen scripts
write headers); nothing is downloaded, installed or flashed."""
import os
import subprocess
import sys
from pathlib import Path

APP = Path.cwd().resolve()                       # cores/optimist/fm1base/optimist
BASE = APP.parent                                # cores/optimist/fm1base (fm1-base, Optimist's fork)
OPT = BASE.parent                                # cores/optimist (Optimist's tree)
PROFILE, RELEASE, APP_END = "mots-config", "0.5", "0xce000"

(APP / "build").mkdir(parents=True, exist_ok=True)
cfg = APP / "build" / f"rfm1-{PROFILE}.config"
r = subprocess.run([sys.executable, str(OPT / "tools" / "builder" / "configure.py"), "--profile", PROFILE,
                    "--write", str(cfg)], cwd=OPT, capture_output=True, text=True)
if r.returncode or not cfg.is_file():
    sys.stderr.write(r.stdout + r.stderr)
    raise SystemExit(f"optimist_gen: the builder did not write {cfg}")
for k in [k for k in os.environ if k.startswith("FELUCCA_")]:
    del os.environ[k]                            # (tools/fm1base.py env_for: none of the shell's)
os.environ.update(OPTIMIST=str(OPT), OPT_CONFIG=str(cfg), FM1B_APP_END=APP_END)
for k in ("OPT_PROFILE", "FM1B_PLUGIN_KB", "OPT_TREE_COPY"):
    os.environ.pop(k, None)
sys.path.insert(0, str(BASE / "tools"))
import build  # noqa: E402  (fm1-base's tools/build.py)

build.build_rfm1 = lambda: 0                     # (generate() only: the glue compiles the simulator itself)
sys.argv = ["build.py", str(APP), "--rfm1", "--release", RELEASE]
os.chdir(BASE)
build.main()
