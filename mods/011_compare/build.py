# SPDX-License-Identifier: MIT
# Run from the repo root: python mods/011_compare/build.py <official-5.0.1-package> [work folder]
import os, sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "common"))
from cc import build

build(__file__, "Compare: Shift + click on the Preset knob", 0x081BC800, 0x200, [
    (0x08144464, "{bl &button}", "4a f0 4c ff"),
    (0x0814264E, "{bl &loaded_hook}", "88 f8 04 30"),
])
