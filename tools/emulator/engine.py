# SPDX-License-Identifier: MIT
"""The two main chips of the MiniFreak, running the firmware of a .mnf package.

CM7 (audio): its code is translated to C once (recomp.py), compiled and then runs natively.
CM4 (control): notes, parameters and texts, run in the Unicorn emulator when needed.
Both see the same shared memory (SRAM4, 0x38000000)."""
import ctypes, hashlib, os, struct, subprocess, sys, zipfile
from unicorn import *
from unicorn.arm_const import *
from recomp import Recompiler

HERE = os.path.dirname(os.path.abspath(__file__))
CACHE = os.path.join(os.path.expanduser("~"), ".modfreak-emulator")   # Python from the Store hides files in AppData
STOP, SHARED = 0x081FFFF0, 0x38000000
VERSION = "3"                                                  # change to force a new translation
REGIONS = ((0, 0x10000), (0x08000000, 0x200000), (0x10000000, 0x48000), (0x20000000, 0x100000), (0x24000000, 0x80000),
           (0x30000000, 0x48000), (0x38000000, 0x110000), (0x90000000, 0x1000000), (0xC0000000, 0x4000000))
# what a first start shows; the middle two only happen once per firmware
STEPS = ("Reading the firmware", "Translating its audio code", "Compiling it for this computer", "Starting the synth")
SAMPLE, SAMPLE_LEN = 0x38010000, 0x20000                       # where the emulator keeps the sample of the sample engines


def image(package, key):
    z = zipfile.ZipFile(package)
    r = z.read(next(n for n in z.namelist() if key in n))
    return r[64:64 + struct.unpack_from("<I", r, 8)[0]]


def machine():
    u = Uc(UC_ARCH_ARM, UC_MODE_THUMB)
    u.ctl_set_cpu_model(UC_CPU_ARM_MAX)
    for a, n in REGIONS: u.mem_map(a, n)
    u.mmio_map(0x40000000, 0x20000000, lambda *a: 0xFFFFFFFF, None, lambda *a: None, None)
    u.mem_map(0xE0000000, 0x100000)
    u.reg_write(UC_ARM_REG_C1_C0_2, 0xF << 20)
    u.reg_write(UC_ARM_REG_FPEXC, 0x40000000)
    return u


def call(u, f, *a, sp):
    for r, v in zip((UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3), a): u.reg_write(r, v & 0xFFFFFFFF)
    u.reg_write(UC_ARM_REG_SP, sp)
    u.reg_write(UC_ARM_REG_LR, STOP | 1)
    u.emu_start(f | 1, STOP, count=50_000_000)
    if u.reg_read(UC_ARM_REG_PC) != STOP: raise RuntimeError("stopped at %08x" % u.reg_read(UC_ARM_REG_PC))
    return u.reg_read(UC_ARM_REG_R0)


class Audio:
    """CM7. One per process: the translated code uses a fixed address range."""
    RAM = ((0, 0x8000), (0x08000000, 0x100000), (0x20000000, 0x20000), (0x24000000, 0x80000), (0x30000000, 0x48000))

    def __init__(s, package, say=print):
        im = image(package, "main_CM7")
        u = machine()
        u.mem_write(0x08000000, im)
        u.mem_write(0, im[0x298:0x298 + 0x7030])               # what the start-up code copies
        u.mem_write(0x20000000, im[0x7F6B8:0x7F6B8 + 0xA78])
        a, b = struct.unpack_from("<HH", im, 0x7F94)           # bl: C++ constructors, or a mod's start-up routine that runs them
        x = (a >> 10) & 1
        off = (((b & 0x7FF) << 1) | ((a & 0x3FF) << 12) | ((~(b >> 11) ^ x) & 1) << 22 | ((~(b >> 13) ^ x) & 1) << 23) - (x << 24)
        call(u, 0x08007F98 + off, sp=0x20020000)
        tick = [0]
        def clock(uc, a, size, data):                          # HAL_GetTick: the set-up waits a few milliseconds
            tick[0] += 5
            uc.reg_write(UC_ARM_REG_R0, tick[0])
            uc.reg_write(UC_ARM_REG_PC, uc.reg_read(UC_ARM_REG_LR))
        k = u.hook_add(UC_HOOK_CODE, clock, begin=0x0800808C, end=0x0800808C)
        call(u, 0x08035128, sp=0x20020000)                     # what main() sets up before the first audio interrupt
        u.hook_del(k)
        u.mem_write(0x2001B1E4, struct.pack("<IIB", SAMPLE_LEN, SAMPLE, 1))
        s.start = [(a, bytes(u.mem_read(a, n))) for a, n in s.RAM]
        s.d = d = ctypes.CDLL(s.library(im, say))
        d.mem_put.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_uint32]
        d.mem_get.argtypes = [ctypes.c_uint32, ctypes.c_void_p, ctypes.c_uint32]
        d.render.argtypes = [ctypes.c_int, ctypes.c_int, ctypes.c_void_p, ctypes.c_void_p]
        d.host_set.argtypes = [ctypes.c_float, ctypes.c_int]
        if not d.mem_open(): raise RuntimeError("the address range for the emulated memory is taken")
        for a, n in REGIONS + ((0x40000000, 0x100000), (0x58000000, 0x100000), (0xE0000000, 0x100000)): d.mem_map(a, n)
        for a in (0x40000000, 0x58000000): s.put(a, b"\xff" * 0x100000)
        s.reset()

    def library(s, im, say):
        src = b"".join(open(os.path.join(HERE, f), "rb").read() for f in ("recomp.py", "runtime.h", "runtime.c", "host.c"))
        name = hashlib.sha256(VERSION.encode() + im + src).hexdigest()[:16]
        dll = os.path.join(CACHE, name + ".dll")
        if os.path.exists(dll): return dll
        os.makedirs(CACHE, exist_ok=True)
        say(STEPS[1])
        mem = dict(s.start)
        end = 0x08000000 + len(im)
        def read(a, n):
            b = 0x08000000 if a >= 0x08000000 else 0
            return mem[b][a - b:a - b + n]
        seeds = {0xFC}
        for a, blob in s.start[1:]:
            blob = im if a == 0x08000000 else blob[:0x1C000] if a == 0x20000000 else blob
            for (v,) in struct.iter_unpack("<I", blob[:len(blob) & ~3]):
                if v & 1 and 0x08000298 <= v < end: seeds.add(v & ~1)
        r = Recompiler(read, [(0xFC, 0x7030), (0x08000298, end)])
        r.build(seeds)
        c = os.path.join(CACHE, name + ".c")
        inc = lambda f: '#include "%s"\n' % os.path.join(HERE, f).replace("\\", "/")
        say(STEPS[2])
        with open(c, "w") as f: f.write(inc("runtime.h") + r.source() + inc("runtime.c") + inc("host.c"))
        p = subprocess.run([sys.executable, "-m", "ziglang", "cc", "-target", "x86_64-windows-gnu", "-march=x86_64_v3", "-O1", "-g0", "-shared",
                            "-ffp-contract=off", "-fno-math-errno", "-w", "-o", dll + ".tmp", c], stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        if p.returncode: raise RuntimeError(p.stdout.decode("utf-8", "replace")[:2000])
        os.replace(dll + ".tmp", dll)
        for f in (c, dll[:-4] + ".lib", dll + ".tmp.pdb", dll[:-4] + ".dll.pdb"):
            if os.path.exists(f): os.remove(f)
        say(STEPS[3])
        return dll

    def put(s, a, b): s.d.mem_put(a, bytes(b), len(b))
    def get(s, a, n):
        b = ctypes.create_string_buffer(n)
        s.d.mem_get(a, b, n)
        return b.raw

    def reset(s):
        for a, b in s.start: s.put(a, b)
        s.put(SHARED, bytes(0x1000))
        s.d.host_reset()

    def render(s, blocks, ftype=0, raw=False):
        """-> bytes of 16 * blocks float samples at 48 kHz (and the six raw voices at 96 kHz)"""
        o = (ctypes.c_float * (16 * blocks))()
        r = (ctypes.c_float * (192 * blocks))() if raw else None
        k = s.d.render(blocks, ftype, o, r)
        if k: raise RuntimeError("audio firmware stopped (%d) at %08x" % (k, s.d.fault() & 0xFFFFFFFF))
        return (bytes(o), bytes(r)) if raw else bytes(o)

    def levels(s):
        a = (ctypes.c_float * 18)()
        s.d.host_levels(a)
        return list(a)


class Control:
    """CM4: parameters, notes and texts."""
    PARAM, UIPARAM, ROUTER, EVENT = 0x081AD7FC, 0x081AD7F8, 0x10008BB4, 0x20040000

    def __init__(s, package):
        im = image(package, "main_CM4")
        s.u = u = machine()
        u.mem_write(0x08120000, im)
        u.mem_write(0x10000000, im[0x081B9694 - 0x08120000:0x081B9694 - 0x08120000 + 0x64C])
        s.call(0x081AACF8)
        s.popups()
        u.mem_write(SHARED, bytes(0x1000))
        s.len = len(im)

    def call(s, f, *a): return call(s.u, f, *a, sp=0x20080000)
    def r32(s, a): return struct.unpack("<I", s.u.mem_read(a, 4))[0]
    def text(s, a):
        b = bytes(s.u.mem_read(a, 64))
        return b[:b.find(b"\0")].decode("latin1")

    def set(s, n, v, group=PARAM):
        o = s.r32(group)
        s.call(s.r32(s.r32(o) + 8), o, n, v)

    def get(s, n, group=PARAM):
        o = s.r32(group)
        v = s.call(s.r32(s.r32(o) + 12), o, n) & 0xFFFF
        return v - 0x10000 if v & 0x8000 else v

    def note(s, note, velocity, on):
        s.u.mem_write(s.EVENT, bytes([note, velocity, 1 if on else 0, 0, 0, 0, 0, 0]))
        s.call(0x081601DC, s.ROUTER, s.EVENT)

    # ---- texts
    UI, POPUP = 0x10010834, 0x20050000

    def popups(s):
        """the pop-up of the Type knob needs a screen object: give it one and read the text"""
        s.shown = False
        def open_(u, a, size, data):
            s.shown = True
            u.mem_write(s.UI + 0x65C, struct.pack("<I", s.POPUP))
            u.reg_write(UC_ARM_REG_R0, 1)
            u.reg_write(UC_ARM_REG_PC, u.reg_read(UC_ARM_REG_LR))
        s.u.hook_add(UC_HOOK_CODE, open_, begin=0x0816746C, end=0x0816746C)

    def types(s, osc):
        """[(parameter value, name)] of every type of oscillator 1 or 2, found by turning the Type knob"""
        n, r = 13 if osc == 2 else 3, []
        s.set(4, 0x7FFF if osc == 2 else 0, s.UIPARAM)          # which oscillator the panel edits
        def text(f, *a):
            s.u.mem_write(s.POPUP, bytes(0x80))
            s.u.mem_write(s.UI + 0x65C, bytes(4))
            s.shown = False
            s.call(f, *a)
            return s.text(s.r32(s.POPUP + 0x18)) if s.shown else "Type %d" % (len(r) + 1)
        s.set(n, 0)
        name = text(0x0817E04C, s.UI)
        while len(r) < 80:
            v = s.get(n)
            if r and v == r[-1][0]: break
            r.append((v, name))
            s.u.mem_write(s.EVENT, struct.pack("<Hh", 0x17, 1))
            name = text(0x0818D7D8, 0, s.EVENT)
        s.set(n, 0)
        return r

    def label(s, n): return s.text(s.call(0x0817BDE8, s.UI, n)).strip()
    def value(s, n): return s.text(s.call(0x0817B7C8, s.UI, n)).strip()

    def button(s, control):
        s.u.mem_write(s.EVENT, struct.pack("<HBB", control, 0, 0))
        s.call(0x08189000, 0, s.EVENT)


class Synth:
    def __init__(s, package, say=print):
        s.audio, s.control = Audio(package, say), Control(package)
        s.ftype = 0

    def to_audio(s):
        """what the CM4 wrote: parameters, voice messages"""
        b = bytes(s.control.u.mem_read(SHARED, 0x600))
        s.audio.put(SHARED, b[:0x330])
        for a in range(0x330, 0x420, 20):                      # only new messages: the others may still be waiting
            if b[a + 7]: s.audio.put(SHARED + a, b[a:a + 20])
        s.control.u.mem_write(SHARED + 0x330, bytes(0xF0))

    def to_control(s): s.control.u.mem_write(SHARED + 0x420, s.audio.get(SHARED + 0x420, 0x160))

    def set(s, n, v):
        s.control.set(n, v)
        if n == 24: s.ftype = (v * 7 + 3) >> 15
        s.audio.put(SHARED + 12, bytes(s.control.u.mem_read(SHARED + 12, 0x1C0)))
        s.audio.put(SHARED + 0x1CC, bytes(s.control.u.mem_read(SHARED + 0x1CC, 0x164)))

    def note(s, note, velocity, on):
        if any(s.audio.get(SHARED + 0x330, 240)[7::20]):       # let the audio chip read the previous message first
            s.early += s.audio.render(1, s.ftype)
        s.to_control()
        s.control.note(note, velocity, on)
        s.to_audio()

    early = b""
    def render(s, blocks):
        e, s.early = s.early, b""
        return e + s.audio.render(blocks, s.ftype)

