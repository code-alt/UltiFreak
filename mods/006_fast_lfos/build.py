# SPDX-License-Identifier: MIT
"""Assemble ui.s and audio.s -> patch.json. Only needed after changing the source:

    pip install ziglang
    python mods/006_fast_lfos/build.py"""
import json, os, re, struct, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
SLOT4, SLOT7 = 0x081BB070, 0x0808E000
STEPS = 36
NOTES = [440 * 2 ** ((43 + k - 69) / 12) for k in range(1, STEPS + 1)]   # G#2 to G5
W = tempfile.mkdtemp()


def zig(*a): subprocess.run([sys.executable, "-m", "ziglang", *a], check=True)


def assemble(name, table, slot, cpu, entry):
    """-> code, {label: address}"""
    source = open("%s/%s.s" % (HERE, name), encoding="utf-8").read() + table
    with open("%s/%s.s" % (W, name), "w") as f: f.write(source)
    with open("%s/%s.ld" % (W, name), "w") as f:
        for a in sorted(set(re.findall(r"\bfw_([0-9a-f]{8})\b", source))): f.write("fw_%s = 0x%s;\n" % (a, a))
        f.write("SECTIONS { . = 0x%08x; .text : { *(.text*) } /DISCARD/ : { *(.ARM.*) *(.note*) *(.comment) } }\n" % slot)
    p = "%s/%s" % (W, name)
    zig("cc", "-target", "thumb-freestanding-eabihf", "-mcpu=" + cpu, "-nostdlib", "-Wl,-T," + p + ".ld", "-Wl,--entry=" + entry, "-o", p + ".elf", p + ".s")
    zig("objcopy", "-O", "binary", p + ".elf", p + ".bin")
    code, elf = open(p + ".bin", "rb").read(), open(p + ".elf", "rb").read()
    code += bytes(-len(code) % 4)
    sh, n = struct.unpack_from("<I", elf, 32)[0], struct.unpack_from("<H", elf, 48)[0]
    sec = [struct.unpack_from("<10I", elf, sh + 40 * i) for i in range(n)]
    sym = {}
    for s in sec:
        if s[1] == 2:
            for o in range(s[4], s[4] + s[5], 16):
                nm, v = struct.unpack_from("<II", elf, o)
                a = sec[s[6]][4] + nm
                sym[elf[a:elf.index(b"\0", a)].decode()] = v & ~1
    print("%s: %d bytes, 0x%08x-0x%08x" % (name, len(code), slot, slot + len(code) - 1))
    return code, sym


ui, u = assemble("ui", "  .hword " + ", ".join("%d" % round(x) for x in NOTES) + "\n", SLOT4, "cortex_m4", "rate_turn")
audio, a = assemble("audio", "  .float 100, " + ", ".join("%.6f" % x for x in NOTES + NOTES[-1:]) + "\n", SLOT7, "cortex_m7+fp_armv8d16sp", "lfo1_rate")


def rep(image, address, old, new): return {"image": image, "address": "0x%08x" % address, "old": "hex:" + old, "new": "hex:" + new}


patches = [
    rep("main_CM4", 0x0818E1E4, "ff f7 7e fa", "{bl 0x%08x}" % u["rate_turn"]),
    rep("main_CM4", 0x0818E1F2, "ff f7 77 fa", "{bl 0x%08x}" % u["rate_turn"]),
    rep("main_CM4", 0x0817ABD4, "f8 b5 cd 29", "{b.w 0x%08x}" % u["value_hook"]),
    rep("main_CM4", 0x081226B0, "00 20 00 00", "{word 0x%08x}" % 0x2010),   # the heap ends 16 bytes earlier: room for LAST_TURN
    rep("main_CM7", 0x0803F0F6, "89 f3 0e 09", "{b.w 0x%08x}" % a["lfo1_rate"]),
    rep("main_CM7", 0x0803F1EC, "89 f3 0e 09", "{b.w 0x%08x}" % a["lfo2_rate"]),
    rep("main_CM7", 0x0801AFAE, "a2 88 a3 6a", "{b.w 0x%08x}" % a["rate_to_hz"]),
    {"image": "main_CM4", "address": "0x%08x" % SLOT4, "append": True, "new": "hex:" + ui.hex(" ")},
    {"image": "main_CM7", "address": "0x%08x" % SLOT7, "append": True, "new": "hex:" + audio.hex(" ")},
]
with open(HERE + "/patch.json", "w", newline="\n") as f:
    json.dump({"name": "Fast LFOs: Rate goes on behind 100, up to 784 Hz", "base_version": "5.0.1.2787", "patches": patches}, f, indent=2)
    f.write("\n")
