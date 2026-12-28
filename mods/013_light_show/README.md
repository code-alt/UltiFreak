# Mod 013: light show

> Independent research, not affiliated with or endorsed by Arturia. Arturia and MiniFreak are trademarks of Arturia; the firmware is © Arturia and is not included here. Flashing modified firmware is at your own risk and may void your warranty.

The lights you do not need while playing follow the sound.

**Status: works on the device** (2026-12-28). Also checked in the emulator with the original CM4 code.

## Settings
In **Utility > Misc**, behind LED Intensity. With [Mod 014](../014_mod_menu/README.md) in the package they are in **Utility > Mod Settings** instead, together with those of the other mods. Turn to choose, click to save, like every other setting.

| Light Show | Step pads | Matrix |
|---|---|---|
| Off | dark | the firmware's picture |
| **Rainbow** (default) | a slowly turning rainbow | a drifting blob for every voice, a ring for every new note, sparks |
| Fire | embers, yellow where the notes are | flames where the notes are, sparks fly up |
| Ocean | blue and turquoise waves | two waves, higher when it is louder |
| Stars | pastel stars that twinkle | scattered stars, more when it is louder |
| Meter | level from green to red with a peak mark | bars, low notes on the left |

| Light Sens | |
|---|---|
| Low | only loud notes fill the lights |
| **Medium** (default) | as before there were settings |
| High, Max | twice and four times as sensitive, for quiet sounds |

**While one of the two is open, the show runs in the menu too**, so you can play and compare. As with other settings, a value you turned to stays until power-off even without a click. "Reset Settings" brings back Rainbow and Medium.

## What you see
- Position is the pitch, brightness the volume of the voice, and in every picture except Meter a ripple runs out from each new note over the pads. The window of three octaves follows what you play.
- The matrix lights can only be on or off.
- It follows the voices, not the keys, so arpeggio, sequencer and MIDI notes count too, and releases fade out.

## When the lights go back to work
- **Matrix:** at once when any of its lights changes (matrix knob, a new assignment, a new preset), for two seconds after the last change, and two seconds after the last sound. Also in Sound Edit and the other menus.
- **Pads:** only used on the home page while the sequencer and arpeggiator are off and all steps, pages and the length pad are dark. As soon as the firmware lights one of them, the show leaves the pads.
- All other lights stay as they are.

## Checked in the emulator
Random buttons, knobs, assignments and notes next to the original firmware: its own light states stay identical, no light it has switched on is ever covered, and after the last sound every light is as on the original. The show sends up to about 350 light messages a second when busy, at most 8 every 7 ms.

The menu was walked with the firmware's own drawing code: names, values, limits, "Current", save on click and Reset Settings. The texts and values of all other settings are the same as on the original.

## How it works
The task of the matrix lights runs every 7 ms in the firmware's scheduler. This mod runs behind it, reads the voices and the firmware's record of what is lit, and sends its own light messages. It never writes to that record, so the firmware's picture can always be restored from it. All settings of the mods share the last two bytes of the firmware's settings block, which it saves and checks but never uses, with a mark so that an old block counts as "never set". Details: [notes/cm4.md](../../notes/cm4.md).

| Address | Change |
|---|---|
| `0x081ad21c` | the task of the matrix lights |
| `0x081acfc0`, `0x081acfc4` | set and get of a setting: two new numbers, `0x70` and `0x71` |
| `0x0817a68c` | text of a setting's value |
| `0x0817fc44` | the Misc menu: a copy with two more entries |
| `0x0813355e` | Reset Settings |
| `0x081226ac`, `0x081237bc` | memory, see [mods/README.md](../README.md) |
| `0x081bd100`-`0x081bdf77` | appended: [mod.c](mod.c) |

```bash
python mods/013_light_show/build.py <official-5.0.1-package>
python -I tools/build_mnf.py <official-5.0.1-package> mods/013_light_show/patch.json <output>.mnf
```
