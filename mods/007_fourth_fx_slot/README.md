# Mod 007: a fourth FX slot

> Independent research, not affiliated with or endorsed by Arturia. Arturia and MiniFreak are trademarks of Arturia; the firmware is © Arturia and is not included here. Flashing modified firmware is at your own risk and may void your warranty.

**Status:** the slot itself works on the device and is saved in presets, also in heavy stacks (2026-12-27, then part of mod 006). Modulation was added later and is reported to work as well. The protection from Preset Operations works too.

**Version 2** (2026-12-28) fixes a lock-up of the FX chip with very heavy sets, see below. It works on the device (2026-12-28): no set tried there locked it up.

## Use
The FX **slot button** goes 1, 2, 3, 4, 1. In slot 4 all three slot lights are on and the screen says "FX 4". Everything else works as in slot 3: on/off, Type, the knobs, the knob memory, modulation. Slot 4 comes after the other three.

- **Off by default.** Existing presets do not change, and while it is off the output is the same bit for bit.
- **Modulation:** assign its three knobs in the mod matrix as usual. They are called Time 4, Intensity 4 and Amount 4. Macros take no FX knobs, as on the stock firmware.
- It plays all stock effects except the two vocoders. With [mod 006](../006_custom_fx/README.md) it also plays the added effects.
- The stock firmware has only one Reverb, Delay and Multi Comp, so slot 4 shares them: Reverb in slot 4 is not offered in slots 1 to 3, and the other way round. Any other stock effect can be used three times in total.
- **Very heavy sets** are more than the FX chip can calculate, see below. If the set is too heavy, slot 4 cannot be switched on and the screen says “FX chip: at its limit”. Slot 4's Type knob only shows effects that fit next to the other three. If nothing fits any more, it shows all of them, and the message comes when you switch slot 4 on. While slot 4 is on, slots 1 to 3 skip what does not fit either; while it is off, they offer every type.
- **Utility > Preset Operations** (swap, paste and erase FX) act on slots 1 to 3 and leave slot 4 and its modulation alone. To move an effect in or out of slot 4, use [mod 009](../009_fx_order/README.md).

## Limits
- **The FX chip is full when [mod 006](../006_custom_fx/README.md) is installed too:** 32 bytes of its 128 KB are left (over 99.9 % used), so there is no room for additional effects. This is safe: the chip only reads this storage while it runs. This mod alone takes 896 bytes and leaves 7584.
- The official firmware and MiniFreak V do not know slot 4. MiniFreak V does not show it properly (seen on 2026-12-27); what it does to slot 4 when it saves a preset is not known.
- It changes the FX image. See the risk section of [mod 006](../006_custom_fx/README.md).

## Heavy sets
**What went wrong in version 1:** the stock firmware's heaviest set, Multi Comp, SuperUnison and a vocoder, takes nearly all the time the FX chip has. A fourth effect on top was too much. The chip was then late with every block, which sounds like a bit crusher, and had no time left to read its messages. So it never learned that effects were switched off or a preset loaded, and only a restart helped. Nothing gets damaged by it.

**Version 2** prevents it twice:
1. **Panel:** each effect has a weight ([effects.py](../006_custom_fx/effects.py)). Slot 4 cannot be switched on if the set is above the heaviest one known to work, and with slot 4 on the Type knob skips what would exceed it. A lighter effect than the current one is always offered. The same goes for moving effects with [mod 009](../009_fx_order/README.md). Three effects without slot 4 are never limited.
2. **FX chip:** if its main loop has not run for 11 ms, slot 4 goes silent until its switch or the type of a slot changes. This catches what does not pass the panel, for example presets saved with version 1. There can be a short crackle, and the panel still shows slot 4 as on.

| Set, any order | Weight (limit 92) | On the device, version 1 |
|---|---|---|
| 2 Shimmer, Vocoder Self, SuperUnison | 91.5 | works |
| Multi Comp, Vocoder Self, 2 Chorus | 92 | works |
| Multi Comp, Vocoder Self, SuperUnison and any fourth | 92.25 and more | locks up |
| Multi Comp, Vocoder Self, 2 Shimmer | 101 | locks up |

A switched-off effect in slots 1 to 3 weighs as much as one that is on, because the stock firmware calculates it all the same. Slot 4 weighs nothing while it is off.

## Checked in the emulator
- Lock-up: a model of the timing with the real FX image locks up with version 1 like the device and recovers with version 2, after about 15 ms.
- Panel: in 1600 random steps with heavy sets, every offered set and every refusal is the expected one. The Type knob reaches both ends of the list, slowly and fast.
- Slot 4 plays every effect as in the version that works on the device; switched off, the same samples as the original.
- Panel: random steps behave like the original's slot 3; nothing done in slots 1 to 3 changes slot 4.
- Modulation: the audio core moves the values of slot 4 by exactly as much as those of slot 3.
- Preset Operations: all swaps, pastes and erases of single slots leave slot 4 alone and do the same as the original elsewhere. Pasting a whole preset includes slot 4.

## How it works
The source is shared with mod 006 and lies in its folder; its [build.py](../006_custom_fx/build.py) also makes this patch. The two change the same places, so a third patch file, `006_custom_fx/with_007.json`, holds both. `build_mnf.py` takes it by itself when both mods are given.

A preset has six FX values that the firmware saves and sends but never uses; [slot4.h](slot4.h) describes what they now hold. On the CM4 the panel reaches the FX settings through an object that swaps slot 3's numbers for slot 4's. On the FX chip slot 4 borrows a free unit of a stock effect.

A modulation target is `0x2000` + the number of an FX value. The CM7 accepts all numbers up to 30, so 15, 16 and 24 need no change there.

| Address | Change |
|---|---|
| FX `0x0801673c`, `0x0801caf4` | slot 4: sound, settings |
| FX `0x0800127a` | main loop: tells slot 4 that it ran |
| FX `0x08001968` | the start-up clears slot 4's memory too |
| FX RAM `0x20019a00`-`0x2001ffff` | slot 4 |
| CM4 `0x08189560`, `0x08139990` | slot button, slot selection |
| CM4 `0x08135f20`, `0x081687c8` | setting an FX value, reacting to it |
| CM4 `0x08168aac` and 14 others | panel code reaches the FX settings through slot 4's object |
| CM4 `0x08177606`, `0x08173b32`, `0x081739a2`, `0x08173b42`, `0x081739ac` | "FX 4" on the screen |
| CM4 `0x08180fcc`, `0x081b2958`, `0x081b295c`, `0x081b297c` | assigning modulation, names of the targets |
| CM4 `0x08170be6` and 17 others | Preset Operations: do not move slot 4's modulation |
| CM4 `0x0818bbd6` | Local Control off: slot 4 sends no MIDI CC |

```bash
python -I tools/build_mnf.py --allow-fx-chip <official-5.0.1-package> mods/007_fourth_fx_slot/patch.json <output>.mnf
```
