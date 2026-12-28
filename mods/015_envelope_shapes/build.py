# SPDX-License-Identifier: MIT
# Run from the repo root: python mods/015_envelope_shapes/build.py <official-5.0.1-package> [work folder]
import os, struct, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "common"))
from cc import build, symbols, zig

SLOT7, SIZE7 = 0x0808E1A8, 0x400
RAM_END, RAM = 0x2001B6D8, 144   # memory for 12 envelopes: the cleared part grows, the heap starts behind it
W = sys.argv[2] if len(sys.argv) > 2 else tempfile.mkdtemp()
os.makedirs(W, exist_ok=True)
o = os.path.join(W, "015_audio")
with open(o + ".ld", "w") as f:
    f.write("SECTIONS {\n  . = 0x%08x;\n  .text : { *(.text*) *(.rodata*) . = ALIGN(4); }\n"
            "  /DISCARD/ : { *(.ARM.*) *(.comment) *(.note*) }\n  .bad : { *(.data*) *(.bss*) *(COMMON) }\n"
            "  ASSERT(SIZEOF(.bad) == 0, \"no RAM sections allowed\")\n}\n" % SLOT7)
zig("cc", "-target", "thumb-freestanding-eabi", "-mcpu=cortex_m7", "-O2", "-g", "-ffreestanding", "-fno-builtin", "-fno-sanitize=all",
    "-fno-stack-protector", "-fno-unwind-tables", "-fno-asynchronous-unwind-tables", "-Wall", "-Wextra", "-nostdlib",
    "-Wl,-T," + o + ".ld", "-Wl,--entry=env_hook", "-o", o + ".elf", os.path.join(HERE, "audio.c"))
zig("objcopy", "-O", "binary", o + ".elf", o + ".bin")
code = open(o + ".bin", "rb").read()
code += bytes(-len(code) % 4)
assert len(code) <= SIZE7
print("audio: %d of %d bytes at 0x%08x" % (len(code), SIZE7, SLOT7))


def mov(top, reg, x):
    """movw or movt"""
    return struct.pack("<HH", (0xF2C0 if top else 0xF240) | x >> 12 | (x >> 11 & 1) << 10, (x >> 8 & 7) << 12 | reg << 8 | x & 255)


def rep(address, old, new): return {"image": "main_CM7", "address": "0x%08x" % address, "old": "hex:" + old, "new": "hex:" + new}


hook = symbols(o + ".elf")["env_hook"] | 1
jump = mov(0, 3, hook & 0xFFFF) + mov(1, 3, hook >> 16) + bytes.fromhex("18 47 00 bf 00 bf")   # bx r3

build(__file__, "Envelope shapes: Shift + Attack, Decay, Sustain and Release", 0x081BF100, 0x400, [
    (0x081440F0, "{bl &knob}", "ff f7 56 fc"),
], [
    rep(0x08000298 + 0x18D4, "00 22 16 f8 32 3c f2 77 06 2b 00 f2 73 83", jump.hex(" ")),   # copied to fast memory at the start
    rep(0x08007F4C, "d8 b6 01 20", "{word 0x%08x}" % (RAM_END + RAM)),
    rep(0x08007FB4, "d8 b6 01 20", "{word 0x%08x}" % (RAM_END + RAM)),
    {"image": "main_CM7", "address": "0x%08x" % SLOT7, "append": True, "new": "hex:" + code.hex(" ")},
])
