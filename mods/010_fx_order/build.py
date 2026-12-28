# SPDX-License-Identifier: MIT
# Run from the repo root: python mods/010_fx_order/build.py <official-5.0.1-package> [work folder]
import os, sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "common"))
from cc import build

build(__file__, "FX order: hold the FX slot button and turn FX Type", 0x081BC400, 0x400, [
    (0x081447BA, "{bl &turn}", "49 f0 0d f8"),
    (0x08144452, "{bl &button}", "44 f0 d5 fd"),
])
