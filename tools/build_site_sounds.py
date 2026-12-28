# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Ethan Solace
"""Record the sound clips of the web page from the mods' own code.

Usage (Windows, from the repository root, with the emulator's Python packages and lameenc):
    python tools/build_site_sounds.py <package-with-all-mods.mnf> [oscillators osc_effects fx lfo envelope]

Oscillators, LFOs and envelopes run in the emulator (the firmware's audio code; its analog
filter is a model). The effects of mod 006 are compiled for this computer. Writes
docs/sounds/*.js (MP3 as text, so that the page also works from the disk) and docs/clips.js.
"""
import base64
import ctypes
import json
import os
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path[:0] = [str(ROOT / "tools/emulator"), str(ROOT / "mods/006_custom_fx"), str(ROOT / "mods/003_too_many_oscillators")]
import lameenc  # noqa: E402
import numpy as np  # noqa: E402
import engines  # noqa: E402
from effects import EFFECTS  # noqa: E402
from server import Session  # noqa: E402

SOUNDS, CLIPS = ROOT / "docs/sounds", ROOT / "docs/clips.js"
TICKS = 3000                                 # blocks of 16 samples per second
ENGINE = {e.name: e for e in engines.OSCILLATORS + engines.EFFECTS}
clips, dry_gain = {}, {}
h = None


def knobs(name, *values):
    """percent or named settings -> 0 to 1"""
    r = []
    for i, x in enumerate(values):
        if isinstance(x, str):
            names = ENGINE[name].choices[i].split()
            x = (names.index(x) + .5) / len(names) * 100
        r.append(x / 100)
    return r


def render(sec, notes, osc1, k1, osc2=None, k2=(), sweep=None, raw=(), **preset):
    """notes: (start, note, length, velocity). sweep(time) -> {parameter: 0 to 1}"""
    p = {"Osc1_Volume": .8, "Osc2_Volume": 0, "Env_Attack": .02, "Env_Decay": .3, "Env_Sustain": 1, "Env_Release": .22,
         "Gen_NoteMode": .75, "Gen_RetrigMode": 0, "VeloMod_VCA": .4, **preset}
    h.synth.audio.reset()
    h.preset(p, "clip")
    h.put(3, next(v for v, n in h.types[0] if n == osc1))
    for i, x in enumerate(k1): h.put(4 + i, round(x * 32767))
    if osc2:
        h.put(13, next(v for v, n in h.types[1] if n == osc2))
        h.put(20, 32767)
        for i, x in enumerate(k2): h.put(14 + i, round(x * 32767))
    for n, v in raw: h.put(n, v)
    h.synth.audio.render(600)
    events = sorted([(s, 1, n, v) for s, n, _, v in notes] + [(s + d, 0, n, 0) for s, n, d, _ in notes])
    out, b, total = [], 0, int(sec * TICKS)
    while b < total:
        while events and events[0][0] * TICKS <= b:
            _, on, n, v = events.pop(0)
            h.synth.note(n, v, on)
        if sweep:
            for n, x in sweep(b / TICKS).items(): h.put(n, round(min(1, max(0, x)) * 32767))
        k = min(24, total - b)
        out.append(np.frombuffer(h.synth.render(k), "<f4"))
        b += k
    return np.concatenate(out)[:total * 16].astype("f8")


def save(name_, x, gain=None, at=.35, span=.012, **info):
    x = x.reshape(len(x), -1)
    x = x - x.mean(0)
    peak = np.abs(x).max()
    if not np.isfinite(x).all() or peak < 1e-4: raise SystemExit(f"{name_}: no sound")
    if gain is None:                         # even loudness, no clipping
        w = np.sqrt(np.convolve((x ** 2).mean(1), np.ones(4800) / 4800, "same"))
        gain = min(.16 / np.percentile(w, 90), .89 / peak)
    x = np.clip(x * gain, -.98, .98)
    x[-960:] *= np.linspace(1, 0, 960)[:, None]
    e = lameenc.Encoder()
    e.set_bit_rate(64 if x.shape[1] == 1 else 96)
    e.set_in_sample_rate(48000)
    e.set_channels(x.shape[1])
    e.set_quality(2)
    mp3 = bytes(e.encode((x * 32767).astype("<i2").tobytes()) + e.flush())
    SOUNDS.mkdir(exist_ok=True)
    (SOUNDS / f"{name_}.js").write_text(f'clip("{name_}","{base64.b64encode(mp3).decode()}");\n', newline="\n")
    m = x.mean(1)
    level = [round(99 * min(1, float(np.abs(c).max()) / .9)) for c in np.array_split(m, 120)]
    s = int(at * 48000)
    part = m[s:s + 4800]
    z = np.where((part[:-1] <= 0) & (part[1:] > 0))[0]
    s += int(z[0]) if len(z) else 0
    w = m[s:s + int(span * 48000)]
    w = w[np.linspace(0, len(w) - 1, 128).astype(int)]
    w = w / (np.abs(w).max() + 1e-9)
    clips[name_] = {"sec": round(len(x) / 48000, 2), "level": level, "wave": [round(99 * float(v)) for v in w], **info}
    print(f"{name_:14} {len(x) / 48000:.1f} s {len(mp3) // 1024:3} KB, peak {np.abs(x).max():.2f}, gain {gain:.2f}", flush=True)
    return gain


def pair(name_, title, names, dry_name, dry, wet):
    """an effect and the same notes without it"""
    if dry_name not in dry_gain: dry_gain[dry_name] = save("dry_" + dry_name, dry)
    save(name_, wet, name=title, knobs=names, dry="dry_" + dry_name)


def line(notes, step, length, start=0): return [(start + i * step, n, length, 100) for i, n in enumerate(notes)]
def chord(notes, start, length): return [(start, n, length, 90) for n in notes]
def ramp(t, t0, t1, a, b): return a + (b - a) * min(1, max(0, (t - t0) / (t1 - t0)))


BEAT = [[(48, 118), (54, 80)], [(54, 55)], [(54, 80)], [(56, 60)], [(50, 112), (54, 80)], [(54, 55)], [(48, 105)], [(49, 85)],
        [(48, 118), (54, 80)], [(56, 60)], [(48, 100), (54, 80)], [(58, 80)], [(50, 112), (51, 90)], [(53, 100)], [(55, 100)], [(57, 100)]]
DRUMS = [(i * .15, n, .1, v) for i, hits in enumerate(BEAT) for n, v in hits]


def oscillators():
    k = knobs
    for name, args, options in (
        ("Hard Sync", (2.6, chord((45, 52), 0, 2.2)), dict(k1=k("Hard Sync", 10, 0, 30), sweep=lambda t: {4: ramp(t, 0, 1.2, .05, .9) if t < 1.2 else ramp(t, 1.2, 2.2, .9, .25)})),
        ("Organ", (2.8, chord((55, 60, 64), 0, .55) + chord((57, 60, 65), .7, .55) + chord((55, 59, 62, 67), 1.4, 1)), dict(k1=k("Organ", 70, 60, 25))),
        ("Strings", (3.4, chord((48, 55, 60, 64), 0, 1.3) + chord((45, 57, 60, 65), 1.45, 1.4)), dict(k1=k("Strings", 35, 65, 65), Env_Attack=.32, Env_Release=.35)),
        ("E-Piano", (3.2, chord((53, 57, 60, 64), 0, .9) + line((72, 69, 67), .3, .28, .95) + chord((50, 57, 60, 65), 1.85, 1)), dict(k1=k("E-Piano", 50, 65, 45), Env_Release=.3)),
        ("Phase Dist", (2.6, line((33, 33, 45, 33, 36, 48, 40, 43), .28, .24)), dict(k1=k("Phase Dist", 90, 100, 15), sweep=lambda t: {4: .95 - .8 * (t / .28 % 1)})),
        ("Choir", (3.4, chord((48, 55, 60, 64), 0, 2.9)), dict(k1=k("Choir", 20, 65, 20), sweep=lambda t: {4: ramp(t, .2, 2.8, .05, 1)}, Env_Attack=.25, Env_Release=.35)),
        ("Chip", (2.7, line((57, 53, 60, 55), .65, .6)), dict(k1=k("Chip", "25%", "Minor", 70), sweep=lambda t: {5: (4.5 if t < .6 else 3.5) / 8})),
        ("4-Op FM", (2.9, line((33, 45, 36, 40), .22, .2) + chord((57, 60, 64, 71), .95, 1.5)), dict(k1=k("4-Op FM", "Bass", 75, 55), sweep=lambda t: {4: (1.5 if t < .9 else .5) / 6})),
        ("Chord Stack", (3, line((45, 41, 48, 43), .74, .65)), dict(k1=k("Chord Stack", "Min9", "Open", 35), sweep=lambda t: {4: (9.5 if t < .7 else 8.5 if t < 2.15 else 7.5) / 12}, Vcf_Cutoff=.78)),
        ("Mallet", (2.8, line((60, 67, 72, 76, 74, 67, 71, 79), .2, .18)), dict(k1=k("Mallet", "Marimba", 60, 65), sweep=lambda t: {4: (.5 if t < .75 else 2.5) / 6}, Env_Release=.6)),
        ("Blown", (2.8, line((55, 58, 62, 65, 63), .5, .5)), dict(k1=k("Blown", 45, 40, 25), sweep=lambda t: {4: .4 + .3 * (t / .5 % 1)}, Env_Attack=.12, Gen_NoteMode=0)),
        ("Bowed", (3.3, chord((43, 50), 0, 1.4) + [(1.5, 67, 1.3, 100)]), dict(k1=k("Bowed", 55, 40, 60), Env_Attack=.2, Env_Release=.33)),
        ("Drum", (2.6, DRUMS), dict(k1=k("Drum", "Punch", 50, 50), Env_Release=.6, VeloMod_VCA=.7)),
    ):
        save(ENGINE[name].file, render(*args, name, **options), at=.01 if name == "Drum" else .35, name=name, knobs=ENGINE[name].knobs)


def osc_effects():
    k = knobs
    drums = ("drum", dict(sec=2.8, notes=DRUMS, osc1="Drum", k1=k("Drum", "Punch", 50, 50), Env_Release=.6, VeloMod_VCA=.7))
    for name, (dry_name, p), k2, sweep in (
        ("Wavefolder", ("sine", dict(sec=2.8, notes=line((36, 43, 48), .85, .8), osc1="Phase Dist", k1=(0, 0, 0))), k("Wavefolder", 10, 20, 100), lambda t: {14: .1 + .85 * abs(np.sin(np.pi * t / .85))}),
        ("Freq Shift", ("chords", dict(sec=3, notes=chord((57, 60, 64), 0, .7) + chord((55, 60, 64), .8, .7) + chord((53, 57, 64), 1.6, 1), osc1="E-Piano", k1=k("E-Piano", 40, 80, 40))), k("Freq Shift", 57, 45, 40), None),
        ("Vowel", ("saw", dict(sec=2.8, notes=chord((45, 57, 60, 64), 0, 2.4), osc1="Hard Sync", k1=(0, 0, 0))), k("Vowel", 0, 75, 50), lambda t: {14: .5 - .5 * np.cos(2 * np.pi * t / 1.2)}),
        ("Harmonizer", ("lead", dict(sec=2.8, notes=line((57, 60, 64, 69, 67, 64), .4, .38), osc1="E-Piano", k1=k("E-Piano", 30, 80, 60))), k("Harmonizer", "-12", "+7", 50), None),
        ("Resonator", drums, k("Resonator", "Minor", 75, 60), None),
        ("Erosion", ("organ", dict(sec=2.8, notes=chord((57, 64), 0, 2.4), osc1="Organ", k1=k("Organ", 20, 0, 0))), k("Erosion", 45, 0, 30), lambda t: {15: ramp(t, .4, 2.2, 0, 1)}),
        ("Stutter", drums, k("Stutter", 25, 60, 30), None),
    ):
        e = ENGINE[name]
        pair(e.file, name, e.knobs, dry_name, render(**p), render(**p, osc2=name, k2=k2, sweep=sweep))


def fx():
    folder = (ROOT / "mods/006_custom_fx").as_posix()
    code = f'#include <string.h>\n#include "{folder}/core.h"\n' + "".join(f'#include "{folder}/effects/{e.file}.c"\n' for e in EFFECTS)
    code += ("static Fx S;\n__declspec(dllexport) void go(int e, int n, const float *k, const float *in, float *l, float *r) {\n"
             "  memset(&S, 0, sizeof S);\n  S.fresh = 1;\n  for (int b = 0; b < n; b++, in += 16, l += 16, r += 16) {\n"
             "    for (int i = 0; i < 3; i++) S.knob[i] = (uint16_t)(k[i] * 65535);\n    switch (e) {\n"
             + "".join(f"      case {i}: {e.file}_render(&S, in, in, l, r); break;\n" for i, e in enumerate(EFFECTS)) + "    }\n    S.fresh = 0;\n  }\n}\n")
    tmp = Path(tempfile.mkdtemp())
    (tmp / "fx.c").write_text(code)
    subprocess.run([sys.executable, "-m", "ziglang", "cc", "-target", "x86_64-windows-gnu", "-march=x86_64_v3", "-O2", "-shared", "-w", "-o", str(tmp / "fx.dll"), str(tmp / "fx.c")], check=True)
    go = ctypes.CDLL(str(tmp / "fx.dll")).go
    chords = render(4.2, chord((53, 57, 60, 64), 0, .5) + line((72, 76, 79), .25, .22, .75) + chord((50, 57, 60, 65), 1.6, .6), "E-Piano", knobs("E-Piano", 45, 60, 40), Env_Release=.3)
    held = render(4.2, chord((48, 55, 60, 64), 0, 3.6), "Organ", knobs("Organ", 55, 0, 10), Env_Release=.3)
    settings = {"shimmer": (.66, .6, .5), "spring": (.6, .8, .5), "reverse": (.66, .45, .5), "cloud": (.75, .6, .65), "rotary": (.75, .35, 1), "tremolo": (.7, 1, .95), "tape": (.75, .3, 1)}
    for i, e in enumerate(EFFECTS):
        name, x = ("held", held) if e.file in ("rotary", "tremolo") else ("keys", chords)
        n = len(x) // 16
        g = .07 / np.sqrt(np.mean(x[np.abs(x) > .01] ** 2))          # the level at which the sound arrives at the chip
        buffers = [np.array(settings[e.file], "f4"), (x[:n * 16] * g).astype("f4"), np.zeros(n * 16, "f4"), np.zeros(n * 16, "f4")]
        go(i, n, *(b.ctypes.data_as(ctypes.c_void_p) for b in buffers))
        pair(e.file, e.name, (*e.knobs, "Amount"), name, x, np.stack(buffers[2:], 1).astype("f8") / g)


def text(n, v): return h.c.text(h.c.call(0x0817ABD4, h.c.UI, n, v)).strip()


CUTOFF_LFO1 = 107                            # matrix: LFO 1 to cutoff


def lfo():
    for name, v in (("lfo_slow", 13800), ("lfo_100", 32767), ("lfo_262", 32768 - 4 * 17), ("lfo_784", 32768 - 4 * 36)):
        x = render(2.4, line((45, 57, 45), .75, .7), "Hard Sync", (0, 0, .2), Vcf_Cutoff=.55, Vcf_Resonance=.5, raw=((48, v), (CUTOFF_LFO1, 22000)))
        save(name, x, span=.04, name=text(48, v))


def envelope():
    def time(s):                             # shown time = 0.2 x + 9.8 x^3 seconds
        x = np.linspace(0, 1, 32768)
        return int(np.searchsorted(.2 * x + 9.8 * x ** 3, s))
    gain = None
    for name, title, n, v in (("env_plain", "ADSR", 0, 0), ("env_delay", "Delay", 7, time(.6)), ("env_hold", "Hold", 8, time(.6)), ("env_fade", "Slope left", 9, 7864),
                              ("env_rise", "Slope right", 9, 24248), ("env_release", "Release delay", 17, time(.7))):
        x = render(3.2, chord((48, 60, 64, 67), 0, 1.5), "Strings", knobs("Strings", 35, 40, 60), raw=((n, v),) if n else (),
                   Env_Attack=.2, Env_Decay=.35, Env_Sustain=.4, Env_Release=.3)
        if gain is None: gain = .55 / np.abs(x).max()          # the same for all, with room for the louder ones
        save(name, x, gain, name=title, held=1.5)


if __name__ == "__main__":
    if len(sys.argv) < 2: raise SystemExit(__doc__)
    h = Session(sys.argv[1], print)
    print([n for _, n in h.types[0]], [n for _, n in h.types[1]], sep="\n")
    if CLIPS.exists(): clips = json.loads(CLIPS.read_text(encoding="utf-8").split("const CLIPS = ")[1].rstrip(";\n"))
    for part in sys.argv[2:] or ("oscillators", "osc_effects", "fx", "lfo", "envelope"): globals()[part]()
    CLIPS.write_text("// Generated by tools/build_site_sounds.py. Do not edit.\nconst CLIPS = " + json.dumps(clips, separators=(",", ":")) + ";\n", encoding="utf-8", newline="\n")
