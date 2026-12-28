# SPDX-License-Identifier: MIT
# Run from the repo root: python mods/014_light_show/build.py <official-5.0.1-package> [work folder]
import os, sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "common"))
from cc import build

build(__file__, "Light show: matrix and step pads follow the sound", 0x081BD100, 0x1400, [
    (0x081AD21C, "{word &lights+1}", "e9 3d 13 08"),
    (0x081ACFC0, "{word &set+1}", "ad 48 13 08"),
    (0x081ACFC4, "{word &get+1}", "e9 31 13 08"),
    (0x0817A68C, "{b.w &text_hook}", "08 b5 2f 29"),
    (0x0813355E, "{bl &reset_hook}", "d6 f8 ac 30"),
    (0x0817FC44, "{word &misc_menu+4}", "d8 50 1b 08"),
])