# Mod 006: custom FX

> Independent research, not affiliated with or endorsed by Arturia. Arturia and MiniFreak are trademarks of Arturia; the firmware is © Arturia and is not included here. Flashing modified firmware is at your own risk and may void your warranty.

Seven more effects at the end of the FX Type list. No stock effect is replaced. The fourth FX slot, once part of this mod, is now [mod 007](../007_fourth_fx_slot/README.md).

**Status:** version 2 works on the device (2026-12-27), but Shimmer pops next to Multi Comp or a vocoder. Version 3 (2026-12-28) fixes that and works on the device.

## Use
Turn the FX **Type** knob past Vocoder Ext.

| Effect | Knob 1 | Knob 2 | Amount |
|---|---|---|---|
| **Shimmer** | Time: about 0.4 to 13 s, then Hold | Shimmer: how much of the tail climbs in octaves | dry/wet |
| **Spring** | Decay: 0.55 to 4.2 s | Boing: how much the springs chirp | dry/wet |
| **Reverse** | Time: length of the pieces played backwards, 0.04 to 0.74 s | Feedback | dry/wet |
| **Cloud** | Size of the grains, 0.03 to 0.26 s | Scatter | dry/wet |
| **Rotary** | Speed: 0.7 to 7 Hz, with run-up | Drive | dry/wet |
| **Tremolo** | Rate: 0.10 to 25.6 Hz | Width: from tremolo to auto-pan | depth |
| **Tape** | Wobble | Drive | dry/wet |

- Each effect can be used in several slots at once, even three times.
- Each slot remembers the knobs of each added effect until the next preset is loaded, like the stock effects.
- Presets store the effect and its knobs.

## Version 3
- **Pops in heavy stacks:** Shimmer looks for the best place of its octave voices about 107 times per second, and did each search in one block: 35,000 instructions on top of the rest. With Shimmer, Multi Comp, Tremolo and SuperUnison that made 113,000 in one block, and the chip was late. A Multi Comp or vocoder in a slot that is switched off is calculated all the same, so it popped then too. The search is now spread over 17 blocks. The same stack needs at most 80,000, less than the stock firmware's heaviest set (97,000). Shimmer sounds the same.
- **Reverse** goes up to 0.74 s per piece instead of 0.26 s, and the time shown is now that from one turn to the next. Presets with Reverse from before sound longer; turn Time down.
- After a preset is loaded, Reverse is silent for one piece: it has nothing to play yet.
- **Cloud** no longer gets 5 dB quieter when Scatter is turned up.
- **Rotary** shows its speed in Hz.

## Version 2
- **Pops:** the sound reaches the effects at only about 0.05 to 0.1 of full scale and is raised by up to 22 dB behind them. Version 1 kept its delay memory in plain 16-bit steps, which is coarse at that level, and some knobs made the sound jump. Now the memory is 16-bit floating point, tails of quiet notes are 20 to 24 dB cleaner, and knobs glide. This is very likely the cause; the pops are gone on the device.
- **Drive** in Rotary and Tape now acts at the level that really arrives.
- **Pitch Shift** is gone: osc 2's Harmonizer (mod 003) does this per voice and cleaner. Presets that use it play Bit Crusher.
- New: Spring, Reverse, Cloud.

## Risk
- A modified FX image is accepted by the updater and runs (2026-12-27).
- Going back to the official FX image has not been tried yet. The image contains no code to write its own flash, so the update is driven from outside, and the official package should replace it. See [recovery.md](../../notes/recovery.md).
- The package builder changes this image only with `--allow-fx-chip`.

## Limits
- **The FX chip is full.** Together with the [fourth FX slot](../007_fourth_fx_slot/README.md), 32 bytes of its 128 KB are left (over 99.9 % used), so there is no room for additional effects: a new one would have to replace another. Without the fourth slot 800 bytes are left, which is still too little for most effects. This is safe: the chip only reads this storage while it runs, and the build stops if something does not fit.
- **Official firmware and MiniFreak V** show and play Bit Crusher instead. Moving the FX type in MiniFreak V replaces the effect.
- Shimmer's Time is the time until the tail is 60 dB down, measured with Shimmer at 0. More Shimmer makes the tail shorter.
- Turning the Type knob while a note sounds can click, as with the stock effects.

## Checked in the emulator
- FX chip: 60 random rounds with stock effects give the same samples as the original, bit for bit.
- Load per block of 16 samples, all three slots: at most 56,000 instructions with three Shimmers; three of any other added effect stay below 50,000. Three stock SuperUnisons take about 70,000. The time for one block is about 160,000 cycles.
- One effect in slot 4 (mod 007) adds about 1,000 (Tremolo) to 32,000 (Multi Comp) instructions. Four Shimmers take at most 73,000 in a whole block of the firmware, 135,000 before version 3.
- With mod 007, slot 4 plays every added effect like slot 3 does.
- Random knobs: all values finite, no runaway feedback, Amount 0 leaves the sound unchanged.
- Turning any knob during a chord: no jumps.
- Panel: 1477 random steps with stock effects (type, knobs, presets, slots) behave as on the original.
- Panel with the added effects: names, icons, values, knob memory, presets, Bit Crusher's own knobs and values coming back from MiniFreak V.

## How it works
**Types.** A type value `v` means type `(v * 13 + 6) >> 15`. The added effects use sixteenths of Bit Crusher's band that no stock value hits. The fixed places are in [effects.py](effects.py). Everything that is not patched sees Bit Crusher.

| Address | Change |
|---|---|
| FX `0x08014d3c`, `0x08014d5c`, `0x08014d7c` | choice of the effect per slot: `fx_select` ([glue.c](glue.c)) |
| FX `0x0801dee0`-`0x0801fbff` | appended: the effects |
| FX RAM from `0x24068000` | delay memory, one block per slot |
| FX RAM `0x00000040`-`0x0000ffbf` | more delay memory for Reverse: the chip's memory for fast code (ITCM), which the stock firmware does not use |
| CM4 `0x0818dd18` | Type knob: longer list |
| CM4 `0x0817c32c`, `0x0817c864` | knob names and values |
| CM4 `0x0815ca70`, `0x08148252`, `0x0815ce18` | knob memory and its reset |
| CM4 `0x08166a2c` | ignores a type that MiniFreak V sends back rounded |
| CM4 `0x0817e36a`, `0x08177578`, `0x08173848` and others | names and icons on the pages and in the pop-up |
| CM4 `0x0812267c` | the heap ends 336 bytes earlier, room for the knob memory |
| CM4 `0x081bb19c`-`0x081bbb6b` | appended: [ui.c](ui.c) |

To add or remove an effect, edit [effects.py](effects.py) and run [build.py](build.py). 800 bytes are left in the FX image, 32 together with mod 007. A new effect also needs its `load` there. build.py makes three patch files: this mod, mod 007, and `with_007.json` for both together; `build_mnf.py` picks the right one.

```bash
python mods/006_custom_fx/build.py <official-5.0.1-package>
python -I tools/build_mnf.py --allow-fx-chip <official-5.0.1-package> mods/006_custom_fx/patch.json <output>.mnf
```

It combines with all other mods. SHA-256 of 001 to 006 together before the split, as tested on the device: `b1201e02b5550cb84e6a140aefe299170731366079752e8d4d2710725f911935`. The FX and audio images of 001 to 012 together are identical to that build's.
