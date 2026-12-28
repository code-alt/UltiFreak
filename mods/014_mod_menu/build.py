# SPDX-License-Identifier: MIT
# Run from the repo root: python mods/014_mod_menu/build.py <official-5.0.1-package> [work folder]
import os, sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "common"))
from cc import build

build(__file__, "Mod menu: settings of the mods and a guide to them in Utility", 0x081BE500, 0xC00, [
    (0x0817FC28, "{word &top_class}", "e4 10 1b 08"),
    (0x0817FBF2, "40 f6 01 25", "40 f6 01 05"),
    (0x08177B04, "{word &draw_hook+1}", "bf 7a 17 08"),
    (0x081969D4, "{word &turn_hook+1}", "93 69 19 08"),
    (0x081331E8, "{b.w &get_hook}", "a0 f5 69 60"),
    (0x081348AC, "{b.w &set_hook}", "30 b5 a0 f5"),
    (0x0817A702, "{b.w &text_hook}", "bb 49 bb 48"),
    (0x0813355A, "{bl &reset}", "29 f0 e3 fd"),
])
