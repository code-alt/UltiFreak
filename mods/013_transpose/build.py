# SPDX-License-Identifier: MIT
# Run from the repo root: python mods/013_transpose/build.py <official-5.0.1-package> [work folder]
import os, sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "common"))
from cc import build

build(__file__, "Transpose: Shift + Octave moves the keyboard by a semitone", 0x081BCC00, 0x200, [
    (0x0818D320, "{b.w &combo_hook}", "f0 b5 0b 78"),
    (0x08164ECA, "{bl &octave}", "19 f0 8b f8"),
    (0x08134520, "{bl &note_a}", "30 34 61 b2"),
    (0x08144AB2, "{bl &note_b}", "30 35 6d b2"),
])
