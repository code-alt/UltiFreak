# Mods: slots and combinations

> Independent research, not affiliated with or endorsed by Arturia. Arturia and MiniFreak are trademarks of Arturia; the firmware is © Arturia and is not included here. Flashing modified firmware is at your own risk and may void your warranty.

## Combining mods
`tools/build_mnf.py` accepts several patch files and builds them into one package:
```bash
python3 -I tools/build_mnf.py <official-5.0.1-package> mods/002_osc_page_layout/patch.json mods/003_midi_channel_shortcut/patch.json <output-folder>/minifreak_5_0_1_mod002+003.mnf
```
- Before anything is written, the tool checks that no two patches touch the same byte (in place or in appended code). Overlapping mods cannot be combined and the build stops.
- The order of the patch files does not matter: replace patches are applied first, appended code in address order. Both orders give the same file.
- Two mods that do not overlap can still interfere at run time (e.g. both hooking the same behaviour in different places). Therefore only combinations that were **tested on the device** are listed as tested below.

## Slots for appended code
Code appended to the CM4 image gets a **fixed address (slot)** per mod, so that mods with appended code can be combined without moving code. A mod's slot never changes once published. If a mod with a lower slot is not part of a build, the tool fills the gap with zero bytes (never executed).

The original 5.0.1 CM4 image ends at `0x081b9ce0`. The appended code must stay below `0x081c0000` (end of the assumed 128 KB flash sector), which leaves 25 KB.

| Slot | Mod | Size | Notes |
|---|---|---|---|
| `0x081b9ce0`–`0x081b9d7f` | 003_midi_channel_shortcut | 160 bytes | v7: 112 bytes |
| `0x081b9d80`–`0x081ba9bf` | 004_too_many_oscillators | 3136 bytes (v3) | works on the device |
| `0x081ba9c0`–`0x081bafff` | reserved for 004 | | room to grow |
| `0x081bb000`–`0x081bb06f` | free | 112 bytes | was 005 until 2026-12-28 |
| `0x081bb070`–`0x081bb19b` | 006_fast_lfos | 300 bytes | works on the device |
| `0x081bb19c`–`0x081bc1ff` | 007_custom_fx, 008_fourth_fx_slot | 2504 bytes, 2248 bytes, both 4084 | one place for both, see below; the code of both works on the device |
| `0x081bc200`–`0x081bc3ff` | 005_analog_filter_types | 128 bytes | works on the device; the setting is not tested there yet |
| `0x081bc400`–`0x081bc7ff` | 010_fx_order | 944 bytes | works on the device |
| `0x081bc800`–`0x081bc9ff` | 011_compare | 408 bytes | works on the device |
| `0x081bca00`–`0x081bcbff` | 012_saved_values | 476 bytes | works on the device; the setting is not tested there yet |
| `0x081bcc00`–`0x081bcdff` | 013_transpose | 368 bytes | v1 works on the device, v2 (2026-12-27) not tested yet |
| `0x081bce00`–`0x081bd0ff` | 009_keep_sequence | 760 bytes | v3 (2026-12-27) and the setting not tested on the device yet |
| `0x081bd100`–`0x081be4ff` | 014_light_show | 3704 bytes | not tested on the device yet |
| `0x081be500`–`0x081bf0ff` | 015_mod_menu | 2732 bytes | not tested on the device yet |
| `0x081bf100`–`0x081bf4ff` | 016_envelope_shapes | 800 bytes | not tested on the device yet |
| `0x081bf500`– | free | | next mod with appended code starts here (address and size multiples of 4) |

**015** holds the settings of the other mods and a guide to them. It recognises a mod by one changed word (`place` and `original` in its [mod.c](015_mod_menu/mod.c)). A new mod with something to press gets a page there; if a listed mod no longer changes that word, pick another one.

**Settings** of the mods share two bytes, see `settings()` in [common/cm4.h](common/cm4.h). Each mod only reads its own; when nothing was ever set, it behaves as if 015 did not exist.

**007 and 008** change the same places. When both are chosen, the tool uses `007_custom_fx/with_008.json` instead of the two patch files (field `combined` in the patch).

**009 to 016** are built by [common/cc.py](common/cc.py) and share 768 bytes of RAM. Each carries the same two patches for that; the tool makes identical patches once.

RAM: 004 takes 256 bytes from the start of the CM4's heap (`0x10013ef0`–`0x10013fef`), 006 takes 16 bytes from its end (`0x1001dff0`–`0x1001dfff`), 007 and 008 the 320 bytes below (`0x1001deb0`–`0x1001dfef`), 009 to 016 the 768 bytes below those (`0x1001dbb0`–`0x1001deaf`, see [common/cm4.h](common/cm4.h)). The start-up code clears the last part.

### Buttons
No gesture is used twice, and none takes one from the stock firmware (checked against its table of combinations at `0x081b83e4` and in the emulator).

| Gesture | Mod | Stock firmware |
|---|---|---|
| Shift + step | 003 | same as the step alone |
| filter Type | 005 | three types |
| FX slot button | 008 | goes on to slot 4 |
| push in Preset + turn it | 009 | only moves the cursor while a name is edited; that stays |
| hold FX slot + turn FX Type | 010 | same as turning alone |
| Shift + click Preset | 011 | same as the click alone |
| Shift + Octave | 013 | same as Octave alone |
| Shift + Attack, Decay, Sustain, Release | 016 | same as the knob alone |

The FX slot button acts when it is released, and the firmware itself cancels a click on Preset when the knob was turned, so the gestures do not trigger them. Do not use Seq, Arp, steps and pages for holding: they are touch pads and let go easily.

The CM7 image ends at `0x08080d48`. Appended there: 004 with 46348 bytes, `0x08080d48`–`0x0808c253` (reserved up to `0x0808dfff`), 006 with 424 bytes, `0x0808e000`–`0x0808e1a7`, and 016 with 800 bytes, `0x0808e1a8`–`0x0808e5a7` reserved. The next free CM7 slot starts at `0x0808e5a8`. CM7 RAM: 016 takes 144 bytes from the start of the heap (`0x2001b6d8`–`0x2001b767`).

Synth parameters that the firmware saves but does not use: 016 has 7, 8, 9 and 17. 18 and 19 are free.

The FX image ends at `0x0801dee0`. Appended there: 007 with 7456 bytes, 008 with 832, or both with 8160 (`0x0801dee0`–`0x0801febf`; 320 bytes are left). Its length must stay a multiple of 32. The tool changes this image only with `--allow-fx-chip`.

The test mods 003a and 003b also use `0x081b9ce0`; they are not meant to be combined with anything.

## Tested builds
All for firmware 5.0.1.2787. SHA-256 of the built `.mnf` (the build is deterministic, so your build must give the same hash).

| Mods | SHA-256 | Status |
|---|---|---|
| 002 (v3) | `42c0c78f70bf05fec71f7ebaa3a97bec96276d02975982943aab786f5513e0f5` | tested on the device |
| 003 (v9) | `578b76e82e0b295facf4bbb9a1a29f86090f2421c48c28685c4e3f40f49b8b2b` | tested on the device |
| 002 (v3) + 003 (v9) | `8294714621575bff05194210f9fd4da66aadde48fa4a829e615f68254612d4a8` | tested on the device (Shift + step channel with pop-up incl. power cycle) |
| 002 to 013 | `1316c23e369b680c3814263e1d00c4cd75413feedc26a5a1a19f778a51199fd2` | works on the device (2026-12-27), with 009 v1 and 013 v1: see their pages |
| 002 to 013 | `80b8acf5297af725ce632de0de8511a4d031cf8c5e9cac3b857a45bdac54b660` | works on the device except for 009 v2: see its page |
| 002 to 013 | `d47eceab4bba60f5eb3ad0ade128f62b1798ca1a3b431ed0f1637c250b9b6983` | with 009 v3, not tested on the device yet |
| 002 to 014 | `f04db3f102d386aff1a1fe343ea116a58596fe4a94ec05aa01fe71a11abdfacb` | with 009 v3 and the first light show; only the CM4 image differs from the rows above |
| 002 to 014 | `26ad6f1791e3fa9c00efe0abc9b159e25e225f9212c8bcf07826f1625752f8a8` | the same with the light show's settings, not tested on the device yet |
| 002 to 015 | `5bec494da2be324c4f9cdc32481fbb449940765f0a0bbd80c62615ba8637f805` | with settings and guide in the Utility menu, not tested on the device yet |
| 002 to 016 | `34837aa64df592392d8b14919e424a249537b047f1ecc4c939ee44e51ea9e733` | with the envelope shapes, not tested on the device yet |

The same list in machine-readable form is [builds.json](builds.json), together with the SHA-256 of the official package. The web patcher in `docs/`, published at [durchgemacht.github.io/modfreak](https://durchgemacht.github.io/modfreak/), offers only these combinations and refuses to download a result with any other hash. When a mod or a build changes:

1. update `builds.json` (and this table),
2. regenerate the site data: `python3 -I tools/build_site_data.py` (writes `docs/mods.json`),
3. check the web patcher against the tested builds: `node tools/check_web_patcher.js <official-5.0.1-package> [<build_mnf.py output> …]`.
