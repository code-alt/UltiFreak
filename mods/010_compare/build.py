# SPDX-License-Identifier: MIT
# Run from the repo root: python mods/010_compare/build.py <official-5.0.1-package> [work folder]
import os, sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "common"))
from cc import build

build(__file__, "Compare: Shift + click on the Preset knob", 0x081BF500, 0x400, [
    (0x08144464, "{bl &button}", "4a f0 4c ff"),
    (0x0814264E, "{bl &loaded_hook}", "88 f8 04 30"),
    (0x0814407C, "{b.w &knob_gate}", "f0 b5 b5 29"),
    (0x081453D8, "{b.w &press_gate}", "2d e9 f0 41"),
    (0x08145494, "{b.w &release_gate}", "f0 b5 b5 29"),
    (0x08144144, "{b.w &touch_gate}", "f0 b5 b5 29"),
    (0x0814499C, "{b.w &turn_gate}", "f0 b5 b5 29"),
])
