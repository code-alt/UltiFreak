# Mod 005: all seven analog filter types

> Independent research, not affiliated with or endorsed by Arturia. Arturia and MiniFreak are trademarks of Arturia; the firmware is © Arturia and is not included here. Flashing modified firmware is at your own risk and may void your warranty.

The firmware knows seven types for the analog filter, but the filter's **Type** button reaches only three. With this mod it steps through all seven.

**Status: works on the device** (2026-12-26, built together with 002, 003 and 004). All types are equally loud there.

| Press | Type | Filter outputs switched on | Lights |
|---|---|---|---|
| | LP | low pass | LP |
| 1 | BP | band pass | BP |
| 2 | HP | high pass | HP |
| 3 | Notch | low pass + high pass | LP, HP |
| 4 | LP1 | low pass + band pass | LP, BP |
| 5 | HP1 | band pass + high pass | BP, HP |
| 6 | Notch2 | all three | LP, BP, HP |
| 7 | LP | low pass | LP |

- The names, the lights, the switching and the calibration offsets of the four extra types are Arturia's own code. Only the button skipped them.
- Going from HP back to LP takes five presses instead of one. [Mod 015](../015_mod_menu/README.md) has a setting for that: with **Filter Types: 3** the button works as on the original firmware, and from one of the extra types it goes to LP. Sounds with an extra type keep it.
- The display draws Notch and Notch2 with curves of their own; the firmware drew both like BP.
- The type is saved in the preset with Arturia's own values. MiniFreak V knows all seven values, but its menu hides the extra four.
- Shift + Type and Select + Type work as before.

## What to listen for
With Saw and some resonance, sweep the cutoff in each type. Then save a preset with an extra type and load it again.

## How it works
| Address (CM4) | Change |
|---|---|
| `0x081891d6` | Type button: jump to `filter_step`, which sets parameter 24 to the next of the seven values, `(type * 32767 + 3) / 6` |
| `0x08172c3a` | filter page: jump to `filter_curve`, which draws types 3 and 6; the others continue in the original code |
| `0x081bc200`-`0x081bc27f` | appended code, 128 bytes ([filter.s](filter.s)) |

It changes only the CM4 image and combines with 002, 003 and 004. After changing `filter.s`, run [build.py](build.py) to update `patch.json`. Background: [notes/filters_and_fx.md](../../notes/filters_and_fx.md).
