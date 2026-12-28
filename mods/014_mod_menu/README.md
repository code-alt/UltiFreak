# Mod 014: mod menu

> Independent research, not affiliated with or endorsed by Arturia. Arturia and MiniFreak are trademarks of Arturia; the firmware is © Arturia and is not included here. Flashing modified firmware is at your own risk and may void your warranty.

Two entries at the end of the Utility menu: the settings of the added mods, and how to use them.

**Status: works on the device** (2026-12-28). Also checked in the emulator with the original CM4 code.

**Both show only what is in your package.** Without a mod that has settings, Mod Settings is not there.

## Utility > Mod Settings
Turn to choose, click to save, like every other setting. "Reset Settings" in Misc brings back the defaults.

| Setting | Values | For |
|---|---|---|
| Push Turn Keeps | **Seq+Tempo**, Sequence, Tempo | [008](../008_keep_sequence/README.md): what stays when you push the Preset knob in and turn it. The rest comes from the new sound |
| Filter Types | 3, **7** | [004](../004_analog_filter_types/README.md): what the filter's Type button reaches. 3 = as on the original firmware |
| Saved Values | Off, **On** | [011](../011_saved_values/README.md): the "=" at the stored value |
| Light Show | Off, **Rainbow**, Fire, Ocean, Stars, Meter | [013](../013_light_show/README.md) |
| Light Sens | Low, **Medium**, High, Max | [013](../013_light_show/README.md) |

If you later build a package without this mod, the others keep what you chose. Use Reset Settings first if you do not want that.

## Utility > Mod Guide
Click a mod to read how it is used, turn to go on to the next one, click to go back.

| Page | Text |
|---|---|
| Keep Sequence | Push + turn Preset: next sound, keeping seq, tempo or both |
| Compare Edits | Shift + click Preset: saved or edited one. Saved is locked |
| Transpose | Shift + Octave: one semitone. Both Octaves: reset |
| FX Order | Hold FX slot button, turn FX Type: moves the effect |
| FX Slot 4 | FX slot button: goes 1, 2, 3, 4. In slot 4 all 3 lights are on |
| MIDI Channel | Shift + step 1-16: MIDI output channel, saved at once |
| Filter Types | Filter Type button: LP, BP, HP, Notch, LP1, HP1, Notch2 |
| Env Shapes | Shift + ADSR knobs: Delay, Hold, Slope, Release Delay |
| Fast LFOs | LFO Rate: stop at 100, then go on to 784 Hz. Sync must be off |
| Saved Values | Turn a knob back: "=" appears at the saved value |
| More Osc Types | Osc Type: turn on past the stock types, for both oscillators |
| More Effects | FX Type: turn on past Vocoder Ext for seven more |
| Light Show | See Mod Settings: Light Show and Light Sens |

Mod 001 has no page, as there is nothing to press. Without any other mod the list is empty.

## Checked in the emulator
- Every setting: values, limits, "Current", save on click and Reset Settings, in packages with all mods and with some. The texts and values of the firmware's own settings are the same as on the original.
- Filter Types: the button from each of the seven types, with both values. Push Turn Keeps: 150 tries with each value; what should stay is bit for bit the same, everything else is the new preset. Saved Values off: no sign on any knob.
- All pages opened and turned through. Every title and line was measured with the screen's font: at most 127 of 128 pixels. The eight original entries of the menu open as before.

## How it works
A sub-menu of the firmware has a class in front of it that hands out its entries. The Utility menu gets a class with two entries more, and the class of the new menus hands out only entries of mods that are there: each knows one word of the original firmware that its mod changes. The pages are entries of type 12, which the menu's tables contain but no entry uses. The settings have the numbers `0x70` to `0x74`, behind the firmware's last one, and share the last two bytes of its settings block. Details: [notes/cm4.md](../../notes/cm4.md).

| Address | Change |
|---|---|
| `0x0817fc28`, `0x0817fbf2` | the Utility menu: class and number of entries |
| `0x081331e8`, `0x081348ac` | get and set of a setting |
| `0x0817a702` | text of a setting's value |
| `0x0813355a` | Reset Settings |
| `0x08177b04`, `0x081969d4` | drawing and turning in an entry of type 12 |
| `0x081226ac`, `0x081237bc` | the same two patches as in the other mods from 008 on; the memory is not used here |
| `0x081be500`-`0x081befab` | appended: [mod.c](mod.c) |

```bash
python mods/014_mod_menu/build.py <official-5.0.1-package>
python -I tools/build_mnf.py <official-5.0.1-package> mods/014_mod_menu/patch.json <output>.mnf
```
