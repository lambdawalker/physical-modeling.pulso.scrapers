#!/usr/bin/env python3
"""Load the two trusted Surco bundles from an installation directory."""
from pathlib import Path
import subprocess
import sys

checker = Path(__file__).resolve().parents[1] / "Source/vendor/pulso/common/tools/check_vst3.py"
folder = Path(sys.argv[1])
subprocess.run([sys.executable, checker, "--load",
                folder / "Surco.vst3", folder / "SurcoMulti.vst3"], check=True)
