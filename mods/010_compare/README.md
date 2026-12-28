# Mod 010: compare

> Independent research, not affiliated with or endorsed by Arturia. Arturia and MiniFreak are trademarks of Arturia; the firmware is © Arturia and is not included here. Flashing modified firmware is at your own risk and may void your warranty.

Hear the stored sound next to your edits.

**Status: works on the device** (2026-12-27). Also checked in the emulator with the original CM4 code.

## Use
**Shift + click on the Preset knob:** the stored sound. Once more: your edited sound. The pop-up says "Saved" or "Edited".

- Works from the home screen, as often as you like.
- Nothing is written to the preset memory.
- Edits you make on the stored sound start a new comparison. The older version stays in the firmware's list of snapshots.
- "No edits" means there is nothing to compare: the preset is unchanged, or another one has been loaded.

Shift + **turning** the Preset knob is still the preset filter.

## Limits
- Switching loads a preset, so held notes and tails stop.

## Checked in the emulator
60 random edits with one to three comparisons each: both versions come back bit for bit. New edits in between and other presets in between: right. 700 random panel steps without the gesture behave as on the original.

## How it works
The firmware keeps up to four snapshots of edited sounds. Going to the stored sound is its own load with a snapshot; going back is its own restore, and the snapshot is then removed from the list.

| Address | Change |
|---|---|
| `0x08144464` | click on the Preset knob |
| `0x0814264e` | pop-up behind the load |
| `0x081226ac`, `0x081237bc` | memory, see [mods/README.md](../README.md) |
| `0x081bc800`-`0x081bc997` | appended: [mod.c](mod.c) |

```bash
python mods/010_compare/build.py <official-5.0.1-package>
python -I tools/build_mnf.py <official-5.0.1-package> mods/010_compare/patch.json <output>.mnf
```
