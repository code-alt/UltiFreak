# SPDX-License-Identifier: MIT
# Run from the repo root: python mods/012_saved_values/build.py <official-5.0.1-package> [work folder]
import os, sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "common"))
from cc import build

build(__file__, "Saved values: a knob shows when it is back at the stored value", 0x081BCA00, 0x200, [
    (0x08142646, "{bl &announce}", "ff f7 1b fd"),
    (0x081425B6, "{bl &announce}", "ff f7 63 fd"),
    (0x08142436, "{bl &restored}", "ff f7 23 fe"),
    (0x08142386, "{bl &announce}", "ff f7 7b fe"),
    (0x0817A334, "{b.w &value_hook}", "10 b5 0e 4b"),
])
