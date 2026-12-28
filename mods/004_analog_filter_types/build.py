# SPDX-License-Identifier: MIT
"""Assemble filter.s -> patch.json. Only needed after changing the source:

    pip install ziglang
    python mods/004_analog_filter_types/build.py"""
import json, os, re, struct, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
SLOT = 0x081BC200
source = open(HERE + "/filter.s", encoding="utf-8").read()
W = tempfile.mkdtemp()
with open(W + "/f.ld", "w") as f:
    for a in sorted(set(re.findall(r"\bfw_([0-9a-f]{8})\b", source))):
        f.write("fw_%s = 0x%s;\n" % (a, a))
    f.write("SECTIONS { . = 0x%08x; .text : { *(.text*) } /DISCARD/ : { *(.ARM.*) *(.note*) *(.comment) } }\n" % SLOT)
zig = lambda *a: subprocess.run([sys.executable, "-m", "ziglang", *a], check=True)
zig("cc", "-target", "thumb-freestanding-eabihf", "-mcpu=cortex_m4", "-nostdlib", "-Wl,-T," + W + "/f.ld",
    "-Wl,--entry=filter_step", "-o", W + "/f.elf", HERE + "/filter.s")
zig("objcopy", "-O", "binary", W + "/f.elf", W + "/f.bin")
code, elf = open(W + "/f.bin", "rb").read(), open(W + "/f.elf", "rb").read()

# addresses of the two entries
sh, n = struct.unpack_from("<I", elf, 32)[0], struct.unpack_from("<H", elf, 48)[0]
sec = [struct.unpack_from("<10I", elf, sh + 40 * i) for i in range(n)]
sym = {}
for s in sec:
    if s[1] == 2:
        for o in range(s[4], s[4] + s[5], 16):
            nm, v = struct.unpack_from("<II", elf, o)
            a = sec[s[6]][4] + nm
            sym[elf[a:elf.index(b"\0", a)].decode()] = v & ~1
assert len(code) % 4 == 0

patch = lambda a, old, new: {"image": "main_CM4", "address": "0x%08x" % a, "old": "hex:" + old, "new": "hex:" + new}
patches = [
    patch(0x081891D6, "00 2b 00 f0 42 82", "{b.w 0x%08x} 00 bf" % sym["filter_step"]),
    patch(0x08172C3A, "05 28 7d d8", "{b.w 0x%08x}" % sym["filter_curve"]),
    {"image": "main_CM4", "address": "0x%08x" % SLOT, "append": True, "new": "hex:" + code.hex(" ")},
]
with open(HERE + "/patch.json", "w", newline="\n") as f:
    json.dump({"name": "Analog filter: all seven types on the Type button", "base_version": "5.0.1.2787", "patches": patches}, f, indent=2)
    f.write("\n")
print("%d bytes, 0x%08x-0x%08x" % (len(code), SLOT, SLOT + len(code) - 1))
