# UltiFreak

**Fifteen mods for the Arturia MiniFreak, firmware 5.0.1.** New oscillators and effects, a fourth FX slot, all seven analog filter types, audio-rate LFOs, more envelope controls, and shortcuts that make the synth quicker to use. Take all of them or only the ones you want.

> **Flashing modified firmware is at your own risk and may void your warranty.** It can leave the synth unusable. There are two known ways back, see [notes/recovery.md](notes/recovery.md), but no guarantee that they work for you.
>
> Not affiliated with, endorsed by or supported by Arturia. This repository contains no Arturia firmware. You need the official package from Arturia.

**[Open the web patcher](https://code-alt.github.io/UltiFreak/)**

Everything here is public and open source: the mods, the patcher, the emulator and the research notes. See [License](#license).

Built on **[modfreak](https://github.com/durchgemacht/modfreak) by [durchgemacht](https://github.com/durchgemacht)**, who worked out how this firmware can be modified at all. See [Credits](#credits).

## Mods

> **Only tested on a MiniFreak 37, not on the MiniFreak 49.** Both use the same firmware file, but some mods might not work on the 49.

### Sound
| Mod | What it does | Status |
|---|---|---|
| [003 too many oscillators](mods/003_too_many_oscillators/README.md) | 13 new oscillators, 7 new effects for osc 1's sound, and osc 1's wavetable, sample and granular engines on osc 2. No stock type is replaced. Also changes the CM7 image. | works on the device; MiniFreak V shows and plays a stock type instead |
| [004 analog filter types](mods/004_analog_filter_types/README.md) | The filter's Type button reaches all seven analog filter types instead of three. | works on the device |
| [005 fast lfos](mods/005_fast_lfos/README.md) | The Rate knob of both LFOs goes on behind 100, in semitones up to 784 Hz. Also changes the CM7 image. | works on the device |
| [006 custom fx](mods/006_custom_fx/README.md) | Seven more effects: Shimmer, Spring, Reverse, Cloud, Rotary, Tremolo, Tape. Changes the FX image. | works on the device |
| [007 fourth fx slot](mods/007_fourth_fx_slot/README.md) | A fourth FX slot, with modulation. Changes the FX image. | works on the device. MiniFreak V does not know it |
| [015 envelope shapes](mods/015_envelope_shapes/README.md) | **Shift + Attack, Decay, Sustain, Release:** delay, hold, a sustain that fades or rises, and a delayed release. Also changes the CM7 image. | works on the device |

### Playing and editing
| Mod | What it does | Status |
|---|---|---|
| [002 midi channel shortcut](mods/002_midi_channel_shortcut/README.md) | **Shift + seq step 1–16** sets the MIDI output channel 1–16, shows it in a short pop-up and saves it (survives a power cycle). The normal step action of that touch is skipped. | tested on the device |
| [008 keep sequence](mods/008_keep_sequence/README.md) | **Push the Preset knob in and turn it:** the next sound, but the same sequence and tempo. | works on the device; the fix for the Push Turn Keeps setting (v4) only checked in the emulator so far |
| [009 fx order](mods/009_fx_order/README.md) | **Hold the FX slot button + turn FX Type:** moves the effect to another slot, with its modulation. | works on the device |
| [010 compare](mods/010_compare/README.md) | **Shift + click Preset:** switches between the stored and the edited sound. The stored one is locked, so edits cannot get lost. | works on the device; the lock (v2) only checked in the emulator so far |
| [011 saved values](mods/011_saved_values/README.md) | A turned knob shows "= 51.4" when it is back at the stored value. | works on the device |
| [012 transpose](mods/012_transpose/README.md) | **Shift + Octave:** transposes the keyboard by a semitone. | works on the device |

### Screen, lights and menu
| Mod | What it does | Status |
|---|---|---|
| [001 osc page layout](mods/001_osc_page_layout/README.md) | Makes the volume bar on the oscillator page 6 instead of 3 pixels wide, so it is easier to read; version 2 also spaces the three icons and the bar evenly. | tested on the device (v3) |
| [013 light show](mods/013_light_show/README.md) | While something sounds, the matrix lights and the unused step pads follow the voices. Five pictures or off, and the sensitivity, in the Utility menu. | works on the device |
| [014 mod menu](mods/014_mod_menu/README.md) | **Utility > Mod Settings:** what push + turn keeps, 3 or 7 filter types, the "=" sign, the light show. **Utility > Mod Guide:** how to use each mod in the package. | works on the device |

No button combination is used twice, and none replaces one of the original firmware; the full list is in [mods/README.md](mods/README.md#buttons). With 014 in the package, the synth explains the others itself in **Utility > Mod Guide**.

## Install
1. Download the official MiniFreak **5.0.1** firmware from Arturia.
2. Open the **[web patcher](https://code-alt.github.io/UltiFreak/)**. To use it offline, download this repository (Code > Download ZIP) and open `docs/index.html`. Add the firmware, pick the mods and click **Build and download**. The file never leaves your computer.
3. Back up your presets.
4. In **MiniFreak V**: Firmware Update, "Upload from file". When it says "Update Successful", wait about a minute for the restart and leave the power on.

**Back to the original:** flash the official file the same way. If the synth does not start normally, hold **Shift + Octave down** while switching it on, then flash the official file.

## Build it on the command line
The same file, with Python 3. For all mods on macOS or Linux:
```bash
python3 -I tools/build_mnf.py --allow-fx-chip <official.mnf> mods/0*/patch.json <output.mnf>
```
In PowerShell:
```powershell
python -I tools\build_mnf.py --allow-fx-chip <official.mnf> (Get-ChildItem mods\0*\patch.json).FullName <output.mnf>
```
For only some of the mods, list their `patch.json` files instead.

## Try it without flashing
[tools/emulator](tools/emulator/) plays a modded or original package on a Windows PC, with the firmware's own oscillator, envelope and voice code. The analog filter is a model, and the effects are missing.

## Documentation
| | |
|---|---|
| [mods/README.md](mods/README.md) | combining mods, memory, button combinations, tested builds |
| [notes/README.md](notes/README.md) | what is known about the firmware, tools, rules for new mods |
| [tools/emulator/README.md](tools/emulator/README.md) | the emulator and how close it is |

## Credits
- **[durchgemacht](https://github.com/durchgemacht)** made [modfreak](https://github.com/durchgemacht/modfreak): the package format, the build tool, the first web patcher, the base of the research notes, and mods 001 and 002 (002 and 003 there). UltiFreak is a separate project that starts from that work, as of December 2026, and changes and extends it.
- **[syl8o](https://github.com/syl8o)** found the hidden Debug menu ([modfreak PR #2](https://github.com/durchgemacht/modfreak/pull/2)).
- **[Ethan Solace](https://github.com/code-alt)** made UltiFreak: mods 003 to 015, the emulator and the notes that go with them, developed with Perplexity.
- modfreak's analysis, tools and documentation were developed with Claude (Anthropic) as co-author.

## License
- Everything except `mods/` and `docs/fonts/`: **GPL-3.0-or-later**, see [LICENSE](LICENSE).
- `mods/`: **MIT**, see [mods/LICENSE](mods/LICENSE).
- `docs/fonts/`: the [Inter](https://rsms.me/inter/) typeface, **SIL Open Font License 1.1**, see [docs/fonts/LICENSE.txt](docs/fonts/LICENSE.txt).

Copyright (C) 2026 durchgemacht (modfreak)<br>
Copyright (C) 2026 Ethan Solace (additions in UltiFreak)

Arturia, MiniFreak, MiniFreak V and MicroFreak are trademarks of Arturia; the firmware is © Arturia.
