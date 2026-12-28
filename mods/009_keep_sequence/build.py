# SPDX-License-Identifier: MIT
# Run from the repo root: python mods/009_keep_sequence/build.py <official-5.0.1-package> [work folder]
import os, sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "common"))
from cc import build

build(__file__, "Keep the sequence: push the Preset knob in and turn it", 0x081BCE00, 0x300, [
    (0x081449E8, "{bl &first}", "fe f7 e6 fb"),
    (0x08144A40, "{bl &next}", "ff f7 68 fa"),
    (0x08145500, "{bl &release}", "1e f0 76 fc"),
    (0x0818F7A4, "{bl &browse}", "db 68 98 47"),
    (0x081AD0B4, "{word &load+1}", "b1 22 14 08"),
    (0x081425EA, "{bl &read_hook}", "06 f5 d8 76"),
    (0x08142602, "{bl &ready_hook}", "a8 f8 06 50"),
])
