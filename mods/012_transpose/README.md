# Mod 012: transpose

> Independent research, not affiliated with or endorsed by Arturia. Arturia and MiniFreak are trademarks of Arturia; the firmware is © Arturia and is not included here. Flashing modified firmware is at your own risk and may void your warranty.

Move the keyboard by semitones.

**Status:** works on the device (2026-12-27). v2 changes only the pop-ups; it is checked in the emulator with the original CM4 code, not on the device yet.

## Use
- **Shift + Octave up or down:** one semitone, up to 12 in both directions. A pop-up shows "Semi tones" and the value.
- **Both Octave buttons:** back to 0, together with the octave.
- Held notes keep their pitch and end properly.

It moves what you play on the keys, also what you record from them, and stays until you change it or switch off. Presets do not store it. Notes arriving over MIDI are not moved.

On the stock firmware, Shift + Octave does the same as Octave alone, so nothing is lost.

**Shift + Octave down while switching on** is still the way into the recovery mode. That happens before this code runs.

## Pop-ups (v2)
The screen does not clean up behind a pop-up that is narrower than the one before ([notes/display.md](../../notes/display.md)). In v1 the edges of the wide "Transpose" box stayed visible around "Octave". Now both boxes are 71 pixels wide: the Octave box has four spaces on each side.

## Checked in the emulator
Two runs of 1500 random key presses, octaves and transpositions, one for each of the two ways a key takes through the firmware: every note is right, and every release belongs to its note.

## How it works
| Address | Change |
|---|---|
| `0x0818d320` | combinations of two buttons |
| `0x08164eca` | the Octave pop-up |
| `0x08134520`, `0x08144ab2` | key to note |
| `0x081226ac`, `0x081237bc` | memory, see [mods/README.md](../README.md) |
| `0x081bcc00`-`0x081bcd6f` | appended: [mod.c](mod.c) |

```bash
python mods/012_transpose/build.py <official-5.0.1-package>
python -I tools/build_mnf.py <official-5.0.1-package> mods/012_transpose/patch.json <output>.mnf
```
