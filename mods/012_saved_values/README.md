# Mod 012: saved values

> Independent research, not affiliated with or endorsed by Arturia. Arturia and MiniFreak are trademarks of Arturia; the firmware is © Arturia and is not included here. Flashing modified firmware is at your own risk and may void your warranty.

Find the stored position of a knob again.

**Status: works on the device** (2026-12-27). Also checked in the emulator with the original CM4 code.

## Use
Turn a knob away and back: when it is at the value stored in the preset, the display shows **= 51.4** instead of 51.4. There is nothing to press.

- Works for synth and FX knobs, including the added effects (007) and slot 4 (008).
- It only appears when you **return** to the value, so a normal turn looks as before.
- "The stored value" is the one of the last load or save.
- [Mod 015](../015_mod_menu/README.md) has a setting to switch the sign off.
- The tolerance is 0.3 of 100, about one small step of a knob.

## Limits
- Sequencer settings are not covered.
- After the firmware brings back a snapshot of another preset, its stored values are not known. The sign then stays away until the next load.

## Checked in the emulator
Knobs of all groups moved away and back, FX in all slots, untouched knobs and snapshots. 700 random panel steps leave the same values as on the original.

## How it works
| Address | Change |
|---|---|
| `0x08142646`, `0x081425b6`, `0x08142386` | behind a load or save: remember the values |
| `0x08142436` | behind a restored snapshot |
| `0x0817a334` | drawing the value below a knob |
| `0x081226ac`, `0x081237bc` | memory, see [mods/README.md](../README.md) |
| `0x081bca00`-`0x081bcbdb` | appended: [mod.c](mod.c) |

```bash
python mods/012_saved_values/build.py <official-5.0.1-package>
python -I tools/build_mnf.py <official-5.0.1-package> mods/012_saved_values/patch.json <output>.mnf
```
