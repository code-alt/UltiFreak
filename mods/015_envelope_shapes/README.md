# Mod 015: envelope shapes

> Independent research, not affiliated with or endorsed by Arturia. Arturia and MiniFreak are trademarks of Arturia; the firmware is © Arturia and is not included here. Flashing modified firmware is at your own risk and may void your warranty.

Four more controls for the main envelope, on its own four knobs.

**Status: works on the device** (2026-12-28). Also checked in the emulator with the original code of both chips.

## How to use it
Hold **Shift** and turn a knob of the envelope. The screen shows the value.

| Knob | With Shift | Range |
|---|---|---|
| Attack | **Env Delay:** silence before the attack begins | Off, then up to 10 s |
| Decay | **Env Hold:** stays at the peak before the decay begins | Off, then up to 10 s |
| Sustain | **Sustain Slope:** left of the center a held note fades out, right of it it rises to the peak | center = Off, 0.1 s at both ends, up to about 20 s next to the center |
| Release | **Release Delay:** the note goes on after you let go, then the release begins | Off, then up to 10 s |

- Everything that uses the envelope follows: the volume, the filter and the Env row of the matrix. The Cycling Envelope is not touched.
- The values belong to the preset and are saved with it. With all four off, the sound is bit for bit the original one.
- The Shift knobs are picked up in the way chosen in the synth's settings, like Shift + Rise and Shift + Fall. With Local Control off they are the plain knobs, also like those.

## Good to know
- The slope begins when the decay has ended. With a long decay it starts late.
- A key that is released before the delay is over makes no sound, unless the release delay is long enough to reach the attack.
- In Mono and Unison, a new key during the release delay takes over as if the old one was still held.
- The original firmware ignores the four values. MiniFreak V does not know them.

## Checked in the emulator
- Delay, hold, release delay and slope against the shown time: within about 1 %. No step between two values is bigger than in the original attack.
- Sound with everything off against the original: identical in all voicing modes and both envelope restart settings.
- About 190 runs (256 with those without any shape) of random playing in Mono, Unison, Poly and Para, with changes while notes sound: no note stays on.
- All other knobs, with and without Shift, in comparison with the original: identical values. All pick-up modes, both ways.
- The audio chip needs about 1 % more time in the worst case.

## How it works
The audio chip (CM7) calculates 12 envelopes 3000 times a second. A jump in front of that step goes to [audio.c](audio.c), which either lets the firmware go on, keeps the value where it is, or (slope) gives its own value. For the release delay it puts the envelope back into the state it had, until the time is over.

The values are in the synth parameters 7, 8, 9 and 17 (Opt1 to Opt3 of oscillator 1 and Opt1 of oscillator 2). The firmware saves and sends them to the audio chip, but uses them nowhere; they are 0 in all factory presets. Slope: 0 = off, 1 to 16383 = fade, from 16385 on = rise. Details: [notes/cm7.md](../../notes/cm7.md), [notes/cm4.md](../../notes/cm4.md).

| Address | Change |
|---|---|
| CM4 `0x081440f0` | a turned knob |
| CM4 `0x081226ac`, `0x081237bc` | memory, see [mods/README.md](../README.md) |
| CM4 `0x081bf100`-`0x081bf41f` | appended: [mod.c](mod.c) |
| CM7 `0x08001b6c` | the step of the envelopes (runs at `0x18d4`) |
| CM7 `0x08007f4c`, `0x08007fb4` | 144 bytes more memory that is cleared at the start; the heap begins behind it |
| CM7 `0x0808e1a8`-`0x0808e4c7` | appended: [audio.c](audio.c) |

```bash
python mods/015_envelope_shapes/build.py <official-5.0.1-package>
python -I tools/build_mnf.py <official-5.0.1-package> mods/015_envelope_shapes/patch.json <output>.mnf
```
