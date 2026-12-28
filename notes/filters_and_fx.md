# Filters and master effects: what is possible (5.0.1)

> Independent research, not affiliated with or endorsed by Arturia. Arturia and MiniFreak are trademarks of Arturia; the firmware is © Arturia and is not included here. Flashing modified firmware is at your own risk and may void your warranty.

As of 2026-12-26. Read from the disassembly and checked in the emulator where stated. Nothing here has run on a device yet.

## Signal path
Osc 1 + osc 2 (CM7, 6 voices) → converter → analog filter and VCA per voice → FX chip. The voices are first mixed behind the analog part, so an effect on the whole sound can only live in the FX chip.

## Four hidden analog filter types (CM4)
The firmware has seven filter types; the Type button reaches three.

| Type | Name in the firmware | Circuit outputs on | GPIOC word at `0x081aecac + 4 * type` |
|---|---|---|---|
| 0 | LP | LP | `0xc0002000` |
| 1 | BP | BP | `0xa0004000` |
| 2 | HP | HP | `0x60008000` |
| 3 | Notch | LP + HP | `0x4000a000` |
| 4 | LP1 | LP + BP | `0x80006000` |
| 5 | HP1 | BP + HP | `0x2000c000` |
| 6 | Notch2 | LP + BP + HP | `0x0000e000` |

- PC13, PC14 and PC15 each switch one filter output into the sum.
- **Names:** `0x081b2cc8`. Used by the display code at `0x08172d60` with a limit of 6.
- **Parameter 24:** decoded as `(v * 7 + 3) >> 15` everywhere. Value of a type: 0, 5461, 10922, 16384, 21845, 27306, 32767.
- **Panel lights:** `0x08167b38` handles all seven.
- **Calibration:** `0x0814f464(type, voice, ...)` adds up the stored offsets of the outputs that are on.
- **Analog update:** `0x0813e70e` reads parameter 24 and calls `0x081500e4`, which writes the GPIO word.
- **The only limit found:** the button handler at `0x081891aa` steps 0 → 1 → 2 → 0. [Mod 004](../mods/004_analog_filter_types/README.md) changes that.
- **Filter page:** `0x08172b7c` draws the curve and the name. Types 0 and 4 share a curve, 2 and 5 too; 1, 3 and 6 all get the BP curve.
- **Shift + Type** (combo 11) and **Select + Type** (combo 56, Debug menu) are taken.
- **MiniFreak V:** `resources/minifreak_internal_params.xml` lists all seven for `Vcf_Type`; `screens/synth.xml` hides four with `exclude-elements="Notch,LP1,HP1,Notch2"`. It therefore uses the same values as the synth, so no rounding as with the added oscillator types is expected.
- Open: how the four sound and how loud they are; why they are hidden.

## Digital filters per voice (CM7)
- ITCM `0x4834`: `bl 0x6fd0` adds osc 1 and osc 2 of one voice. r0, r1 = inputs, r2 = output, r3 = 32 samples, r9 = voice. It is the last step per voice before the shared output stage.
- Cutoff and resonance with all modulation applied: voice `+0x0c` and `+0x0e` (0-65535), calculated before the voices run (`0x0803eeb8`, `0x0803eed8`).
- The same values go to the CM4 as floats at `0x38000440 + 0x30 * voice` (cutoff) and `+4` (resonance), after the voices have run. The source is at `0x2001a8d4 + 0x30 * voice`. A digital type can therefore open the analog filter in the same block.
- The code is copied to RAM at start-up, before `oscillators_init` runs, so that can redirect the call without patching flash.
- Output to the converters: 6 x 32 words of 24 bits at `0x38000960` (second half further up).
- **Prototype in the emulator:** a 4-pole ladder at this place, following the cutoff. All 192 output words of the six voices changed. At 901 Hz, 46 dB less two octaves above. 1890 instructions per voice and block, 1044 bytes.
- The analog filter still follows. A digital type needs it on LP and fully open.

## FX chip
- STM32H750VB according to a [forum post about the teardown](https://gearspace.com/threads/arturia-minifreak.1247878/post-17303113). It has [128 KB of flash](https://www.st.com/resource/en/datasheet/stm32h750ib.pdf). The addresses in the image fit.
- The image is 122592 bytes and starts at `0x08000000`: **8480 bytes are free**. An added engine of mod 003 takes about 2.2 KB on average.
- C++ classes like on the CM7; class tables from `0x0801b3b0`.
- The image contains no flash unlock keys and no jump to a boot loader, and it fills the chip from the first address. So the main chip probably writes it through the chip's built-in ROM loader. If so, a bad FX image could be replaced. **Not proven.**
- `tools/build_mnf.py` changes this image only with `--allow-fx-chip`. [Mod 006](../mods/006_custom_fx/README.md) does, and all three of its versions work on the device (2026-12-27).
- **Messages:** `0x08009958(0x20000998, id, value)`, value 0 to 65535. Per slot (base 0, 9, 18): +0 on, +1 type, +2 to +4 knobs, +5 sub-type. 8 and 17: insert or send. 27: volume.
- **Types:** `(value * 13 + 6) >> 16`, chosen per slot at `0x08014d3c`, `0x08014d5c`, `0x08014d7c`; slot update `0x08006d28`; audio block of 16 samples `0x080164cc`.
- **Path of a value:** the CM4 stores it halved in shared memory from `0x380001cc`, the CM7 copies it unchanged to `0x38000540`. From there the CM4 (`0x0813e560`) sends every changed value to the FX chip, times 4 and limited to 14 bits before that: exactly twice the preset value, without its lowest bit. All 31 values are sent, also those the FX chip ignores (6, 7, 15, 16, 24, 25); mod 006 keeps its fourth slot there.
- **Memory:** the firmware hands out AXI RAM up to `0x24067228`, most of the RAM at `0x30000000` (up to about `0x300411a8`) and of that at `0x38000000`. Buffers that no test touched are still reserved. Free: `0x24067228` up to the stack, and all 64 KB of ITCM at `0x00000000`. After power-on ITCM holds random values.
- **Switched-off slots are calculated all the same**, for every stock effect. Multi Comp and the vocoders are the heaviest (about 33,000 to 35,000 instructions per block). Slot 4 of mod 007 is only calculated while it is on.
- **The limit in practice** (device, 2026-12-28; the numbers are counted in the emulator): 100,000 instructions per block work (Multi Comp, Vocoder Self, two Choruses), 107,000 do not (Multi Comp, Vocoder Self, two Shimmers). The heaviest stock set needs about 97,000 (Multi Comp, Vocoder Self, SuperUnison), up to 101,000 with their heaviest sub-types.
- **What happens above it:** the audio interrupts take all the time, and all interrupts have the same priority. The main loop (`0x0800127a`) never runs again. It alone reads the messages from the main chip, from a 128-byte ring at `0x3800c680`, so the chip never hears that an effect was switched off or a preset loaded, and stays late until the power goes off. Nothing is damaged. A message is `0xaa`, seven bytes and a sum, so the reader finds its way back after lost bytes. Mod 007 v2 makes room by dropping slot 4.
- **Load:** three SuperUnisons take about 70,000 instructions per block, of about 160,000 cycles.
- **Level:** the effects see the converter level directly, about 0.05 to 0.1 of full scale (stock Distortion begins to saturate there). Behind them comes the volume, up to x12.7, and a limiter at 0.89. So delay memory in plain 16-bit steps is too coarse; mod 006 uses 16-bit floating point.
- Open: how the update works.
