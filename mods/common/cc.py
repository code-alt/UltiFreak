# SPDX-License-Identifier: MIT
"""Compiles a small CM4 mod (mod.c) into its patch.json. Used by the build.py of mods 009
and up. Needs zig (pip install ziglang)."""
import json, os, re, struct, subprocess, sys, tempfile, zipfile

BASE, END = 0x08120000, 0x081C0000
COMMON = os.path.dirname(os.path.abspath(__file__))
# Memory for all these mods: the heap ends 0x450 bytes earlier, the start-up clears up to 0x1001deb0
MEMORY = [(0x081226AC, "{word 0x1001fbb0}", "00 00 02 10"), (0x081237BC, "{word 0x1001deb0}", "f0 3e 01 10")]


def zig(*a):
    r = subprocess.run([sys.executable, "-m", "ziglang", *a], capture_output=True, text=True)
    if r.stderr.strip():
        print(r.stderr[:6000])
    r.check_returncode()


def symbols(elf):
    e = open(elf, "rb").read()
    sh, n = struct.unpack_from("<I", e, 32)[0], struct.unpack_from("<H", e, 48)[0]
    sec = [struct.unpack_from("<10I", e, sh + 40 * i) for i in range(n)]
    out = {}
    for x in sec:
        if x[1] == 2:
            st = sec[x[6]]
            for o in range(x[4], x[4] + x[5], 16):
                nm, v = struct.unpack_from("<II", e, o)
                a = st[4] + nm
                out[e[a:e.index(b"\0", a)].decode()] = v & ~1
    return out


def image(package):
    z = zipfile.ZipFile(package)
    r = z.read([x for x in z.namelist() if "minifreak_main_CM4__" in x][0])
    return r[64:64 + struct.unpack_from("<I", r, 8)[0]]


def build(file, name, slot, size, patches, more=()):
    """patches: (address, new, old bytes as a check); in new, &function stands for its address.
    more: finished patches for other images"""
    here, W = os.path.dirname(os.path.abspath(file)), sys.argv[2] if len(sys.argv) > 2 else tempfile.mkdtemp()
    os.makedirs(W, exist_ok=True)
    im = image(sys.argv[1])
    out = os.path.join(W, os.path.basename(here))
    with open(out + ".ld", "w") as f:
        f.write("SECTIONS {\n  . = 0x%08x;\n  .text : { *(.text*) *(.rodata*) . = ALIGN(4); }\n"
                "  /DISCARD/ : { *(.ARM.*) *(.comment) *(.note*) }\n  .bad : { *(.data*) *(.bss*) *(COMMON) }\n"
                "  ASSERT(SIZEOF(.bad) == 0, \"no RAM sections allowed\")\n}\n" % slot)
    zig("cc", "-target", "thumb-freestanding-eabi", "-mcpu=cortex_m4", "-Os", "-g", "-ffreestanding", "-fno-builtin", "-fno-sanitize=all",
        "-fno-stack-protector", "-fno-unwind-tables", "-fno-asynchronous-unwind-tables", "-Wall", "-Wextra", "-nostdlib",
        "-I" + COMMON, "-Wl,-T," + out + ".ld", "-Wl,--entry=" + re.search(r"&(\w+)", patches[0][1])[1], "-o", out + ".elf", os.path.join(here, "mod.c"))
    zig("objcopy", "-O", "binary", out + ".elf", out + ".bin")
    code, sym = open(out + ".bin", "rb").read(), symbols(out + ".elf")
    code += bytes(-len(code) % 4)
    assert len(code) <= size and slot + size <= END, "too big: %d of %d" % (len(code), size)
    P = []
    for a, new, old in MEMORY + patches:
        old = bytes.fromhex(old)
        assert im[a - BASE:a - BASE + len(old)] == old, hex(a)
        if "&" in new:
            s, plus = new.split("&")[1].rstrip("}"), 0
            if "+" in s:
                s, plus = s.split("+")[0], int(s.split("+")[1])
            new = "%s0x%08x}" % (new.split("&")[0], sym[s] + plus)
        P.append({"image": "main_CM4", "address": "0x%08x" % a, "old": "hex:" + old.hex(" "), "new": "hex:" + new})
    P.append({"image": "main_CM4", "address": "0x%08x" % slot, "append": True, "new": "hex:" + code.hex(" ")})
    P += more
    with open(here + "/patch.json", "w", newline="\n") as f:
        json.dump({"name": name, "base_version": "5.0.1.2787", "patches": P}, f, indent=2)
        f.write("\n")
    print("%s: %d of %d bytes at 0x%08x" % (os.path.basename(here), len(code), size, slot))
