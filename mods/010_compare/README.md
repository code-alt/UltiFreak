# Mod 010: compare

> Independent research, not affiliated with or endorsed by Arturia. Arturia and MiniFreak are trademarks of Arturia; the firmware is © Arturia and is not included here. Flashing modified firmware is at your own risk and may void your warranty.

Hear the stored sound next to your edits.

**Status:** v2 works on the device (2026-12-28). v3 only unlocks macros, the touch strip buttons and Play; it is checked in the emulator with the original CM4 code, not on the device yet.

## Use
**Shift + click on the Preset knob:** the stored sound. Once more: your edited sound. The pop-up says "Saved" or "Edited".

- Works from the home screen, as often as you like.
- Nothing is written to the preset memory.
- **The stored sound is locked.** Knobs and buttons that would change it do nothing, and a pop-up says "Compare / Locked". In v1 a knob turned there made that sound the new edited one, and the real edits were lost from the comparison.
- **Still usable:** keys, Octave, Hold, Play, the touch strips as wheels or macros, the buttons that switch the strips, and the Preset knob.
- **Macros** can be played on the stored sound to compare them too. What they change there is gone after the next Shift + click; the edited sound keeps its own macro values. The macro editor (Shift + Macro) stays shut.
- **To edit again:** Shift + click brings your edited sound back. Loading any preset also ends the comparison.
- Your edited sound comes back unchanged, also when MIDI or MiniFreak V changed the stored one meanwhile.
- "No edits" means there is nothing to compare: the preset is unchanged, or another one has been loaded.

Shift + **turning** the Preset knob is still the preset filter.

## Limits
- Switching loads a preset, so held notes and tails stop.
- If Rec is waiting, Play is locked too, because it would start to record.
- The lock is for the panel. MIDI, MiniFreak V and a recording that is already running can still change the sound that is on.

## Checked in the emulator
60 random edits with one to three comparisons each: both versions come back bit for bit. Changes from outside and other presets in between: right.

The lock: every control moved, touched, pressed and turned on the stored sound, and 714 random inputs. The preset stays bit for bit and the edited sound comes back. Macros: 40 rounds on the stored sound change only the macro values, and both sounds come back. Play does the same as on the original.

Without a comparison, 900 random inputs behave as on the original.

## How it works
The firmware keeps up to four snapshots of edited sounds. Going to the stored sound is its own load with a snapshot; going back is its own restore, and the snapshot is then removed from the list.

Everything on the panel arrives through five functions: knob, press, release, touch and turn. Each asks first whether a comparison is on. The release of an ignored press is ignored too.

| Address | Change |
|---|---|
| `0x08144464` | click on the Preset knob |
| `0x0814264e` | pop-up behind the load |
| `0x0814407c`, `0x081453d8`, `0x08145494`, `0x08144144`, `0x0814499c` | knob, press, release, touch, turn: the lock |
| `0x081226ac`, `0x081237bc` | memory, see [mods/README.md](../README.md) |
| `0x081bf500`-`0x081bf8bb` | appended: [mod.c](mod.c) |

```bash
python mods/010_compare/build.py <official-5.0.1-package>
python -I tools/build_mnf.py <official-5.0.1-package> mods/010_compare/patch.json <output>.mnf
```
