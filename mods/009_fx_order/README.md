# Mod 009: FX order

> Independent research, not affiliated with or endorsed by Arturia. Arturia and MiniFreak are trademarks of Arturia; the firmware is © Arturia and is not included here. Flashing modified firmware is at your own risk and may void your warranty.

Change the order of the effects without a menu.

**Status: works on the device** (2026-12-27). Also checked in the emulator with the original CM4 code.

## Use
Hold the FX **slot button** and turn **FX Type**. The effect of the current slot changes places with its neighbour, one slot per click. The panel follows it, and a pop-up shows where it is now.

- On/off, type, all knobs and the sub-type move along, and so does **modulation** from the matrix and the macros.
- With [mod 007](../007_fourth_fx_slot/README.md) it reaches slot 4 as well. Vocoders do not fit there; a pop-up says so and nothing changes. The same happens if the move would switch slot 4 on with a set that is too heavy for the FX chip.
- The slot button alone works as before. After it was held for this, letting go does nothing.

The stock firmware can swap two slots in Utility > Preset Operations. This does the same from the panel.

## Limits
- Delay and Reverb routing (insert or send) belong to the effect, not to the slot, and stay as they are.
- Moving an effect cuts its tail and can click, like changing its type.

## Checked in the emulator
About 1400 random moves with mods 006 and 007, each alone, both and neither: values, modulation, panel slot and pop-up are right every time, in all states of the panel. On the FX chip the result sounds like the same effects set up in the new order.

## How it works
| Address | Change |
|---|---|
| `0x081447ba` | encoders: FX Type with the slot button held |
| `0x08144452` | slot button |
| `0x081226ac`, `0x081237bc` | memory, see [mods/README.md](../README.md) |
| `0x081bc400`-`0x081bc7db` | appended: [mod.c](mod.c) |

```bash
python mods/009_fx_order/build.py <official-5.0.1-package>
python -I tools/build_mnf.py <official-5.0.1-package> mods/009_fx_order/patch.json <output>.mnf
```
