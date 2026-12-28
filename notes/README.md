# Research notes: MiniFreak firmware 5.0.1

> Independent research, not affiliated with or endorsed by Arturia. Arturia and MiniFreak are trademarks of Arturia; the firmware is © Arturia and is not included here. Flashing modified firmware is at your own risk and may void your warranty.

Most of this page was written by [durchgemacht](https://github.com/durchgemacht) as the front page of [modfreak](https://github.com/durchgemacht/modfreak), the project UltiFreak is built on.

## What is known so far
- **Update package:** a `.mnf` file is an uncompressed ZIP with `info.json` and 7 images. Every image has a 64-byte header; byte 1 is an XOR over the payload. No encryption, **no signature**: a modified image with a recomputed XOR sum is accepted. → [notes/firmware_format.md](firmware_format.md)
- **Own messages on the display:** the firmware's text pop-up can be called from mod code (one or two lines, 3 s), without touching the display chip's firmware. Mod 003 uses it. → [notes/display.md](display.md) ("Text pop-up")
- **Longer images work:** new code can be appended behind the end of the CM4 image (length field and padding updated) and is executed; the device accepts the longer image. This is how mod 003 adds its own code without moving anything. → [mods/003a_trampoline_test/README.md](../mods/003a_trampoline_test/README.md), [notes/cm4.md](cm4.md) ("Code cave search")
- **Hardware:** dual-core STM32H7. The **Cortex-M4** is the "brain" (controls, presets, parameters, display layout), the **Cortex-M7** runs the audio engine with 6 voices. Plus an FX processor (STM32H7) and four STM32G0 controllers (display, panel, touch strips, keyboard).
- **CM4 → CM7:** each of the 224 synth parameters is written into shared memory (SRAM4), where the audio engine reads it; most values arrive there halved. 120 parameters have names in the firmware; 0, 87–186 (probably the modulation matrix) and three others have none. → [notes/cm4.md](cm4.md), [notes/cm7.md](cm7.md), [notes/synth_params_5_0_1.md](synth_params_5_0_1.md)
- **MIDI CC output:** a table in the CM4 maps parameters to CC numbers. It matches the CC chart in the user manual, plus one undocumented entry: Filter FM (a MiniFreak 49 control) sends CC 79. With Local Control off the knobs always send CCs, even when "Knob Send CC" is off (checked on the device). → [notes/cm4.md](cm4.md)
- **Link to MiniFreak V:** parameter changes go through a queue to the computer software as Protocol Buffers messages (nanopb); changes coming back from the software are applied the same way and not echoed. The USB transport is not confirmed yet. → [notes/cm4.md](cm4.md)
- **Panel buttons and settings:** button presses and releases go through two UI methods in the CM4 (hookable for mods); global settings (MIDI channels, Local Control, …) live in RAM and are saved to the file system as one block only when confirmed (e.g. the menu's encoder press). The MIDI router follows the manual's Local Control / MIDI Seq/Synth table exactly. → [notes/cm4.md](cm4.md)
- **Hidden Debug menu:** the stock firmware has a menu that is not reachable from Utility. Hold **Select** (oscillator section), then tap **Type** (filter section). Its entry **Click To Load** set to Off loads presets while you turn the Preset encoder, without a click. **Careful:** do not confirm "Format FileSystem" (probably erases the stored presets) or "Calib" (analog calibration) in the same menu, and back up your presets first. → [notes/cm4.md](cm4.md) (found by [syl8o](https://github.com/syl8o), [PR #2](https://github.com/durchgemacht/modfreak/pull/2))
- **Display:** the CM4 sends compact drawing and widget commands over UART; the display controller only renders them. Position and size of elements are therefore decided in the CM4, which makes display mods possible without touching the display controller. → [notes/display.md](display.md)
- **Firmware versions:**
  - **4.0.1 → 5.0.0:** 8 more synth parameters (216 → 224: Filter FM, Pan, 15 matrix "MxCtrl" values). Also new: "Stereo"/"Stereo Distrib" in FX, matrix user destinations in Ctrl, and preset format 15 → 23. The 5.0.x firmware serves both the MiniFreak 37 and the MiniFreak 49.
  - **5.0.0 → 5.0.1:** only the CM4 changed functionally. The fix is in converting presets from older formats; CM7, FX and the UI controllers differ only in build number and date.

  → [notes/version_diff.md](version_diff.md)

## Tools
Python 3, standard library only.

| Tool | Purpose |
|---|---|
| [tools/build_mnf.py](../tools/build_mnf.py) | Builds a modified `.mnf` from the official package and one or more `patch.json` (combined mods; overlapping patches are refused). Only CM4/CM7 may be patched; it checks the old bytes, recomputes the XOR sum and verifies the result. It can also append code at the end of an image (length field and padding are updated) and encodes `{bl …}` / `{b.w …}` / `{word …}` tokens for their final address. |
| [tools/build_site_data.py](../tools/build_site_data.py) | Bundles `mods/builds.json` and the mods' `patch.json` into `docs/mods.json` for the web patcher (`--check` only compares). |
| [tools/check_web_patcher.js](../tools/check_web_patcher.js) | Node script: builds every tested combination with the web patcher (`docs/patcher.js`) and compares the SHA-256 with `mods/builds.json` and with `build_mnf.py` outputs. |
| [tools/extract_for_ghidra.py](../tools/extract_for_ghidra.py) | Strips the headers so the images can be loaded into Ghidra; checks XOR, length and reset vector. |
| [tools/disasm.py](../tools/disasm.py) | Disassembles part of an image. Uses `llvm-objdump` from Apple's Command Line Tools (macOS). |
| [tools/xrefs.py](../tools/xrefs.py) | Finds calls (BL/B.W) and 32-bit literals referring to an address. |
| [tools/param_names.py](../tools/param_names.py) | Generates the synth parameter list from the CM4 image. |
| [tools/emulator](../tools/emulator/) | Playable emulator for Windows: runs a stock or modded 5.0.1 package with the original oscillator, envelope and voice code (analog filter modelled, no effects). Findings: [notes/emulator.md](emulator.md). |

Setting up Ghidra for these images: [ghidra/README.md](../ghidra/README.md).

## Safety rules for new mods
- Never patch the `ui_*` images: the bootloader key combination, which is the way back, probably depends on them. The FX image is only changed with `--allow-fx-chip`.
- Don't shift existing code or data: change bytes in place, or append new code behind the end of the image at the mod's own slot (see [mods/README.md](../mods/README.md)).
- Check every claim about the code in the disassembly before patching.

## Open questions
- Parameters 87–186 have no names (hypothesis: modulation matrix 7 × 13).
- How the firmware tells a MiniFreak 37 from a MiniFreak 49.
- Where the bootloader lives (candidate `0x08100000–0x0811FFFF`) and whether it checks the XOR sum.
- Which USART is connected to which UI controller.

Contributions and notes from others working on the MiniFreak or MicroFreak are welcome.
