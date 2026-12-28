# Mod 008: keep the sequence

> Independent research, not affiliated with or endorsed by Arturia. Arturia and MiniFreak are trademarks of Arturia; the firmware is © Arturia and is not included here. Flashing modified firmware is at your own risk and may void your warranty.

Try other sounds under a running sequence.

**Status:** v3 works on the device (2026-12-28). v4 only corrects two settings; it is checked in the emulator with the original CM4 code, not on the device yet. v1 and v2 used "hold Seq + turn" and did not work reliably on the device.

## Use
**Push the Preset knob in and turn it.** Each step loads the next sound at once, but the sequence and the tempo stay. When you let go, a pop-up says "Seq + Tempo / Kept".

- **Kept:** the steps with their notes and automation, the sequence settings (length, swing, gate and so on) and the tempo.
- **To keep only one of them:** [Mod 014](../014_mod_menu/README.md) has the setting **Push Turn Keeps**: Seq+Tempo (default), Sequence or Tempo. The other one then comes from the new sound. The pop-up says what was kept.
- Turning alone and clicking alone work as before.
- **Nothing is written to the preset memory.** The new sound with your sequence is only saved when you press Save.
- When you then load another preset normally, the firmware first takes a snapshot of the combination, as it does with any edited sound.
- Works from the home screen and the sequencer's page. From the sequencer's page the panel goes home with the first sound, so the name is visible. In Sound Edit nothing happens: there a click that slips would replace the sound being edited.
- The name changes with every step; the sound follows 30 ms after the last one.

## Limits
- A sequence moves the knobs it has automation for, whatever the new sound uses them for.

## Versions
- **v1:** hold Seq + turn. Did nothing on the sequencer's page and lost quick steps, because each one counted from the preset last loaded, not from the one shown. The stock firmware does the same with "Click To Load" off.
- **v2** fixed both, but Seq is a touch pad: it gives no feedback and lets go easily while the other hand turns.
- **v3:** the knob's own switch. The firmware already knows "push and turn" as combination 0 (it moves the cursor when a name is edited) and cancels the click by itself. If the contact opens for a moment while turning, the gesture goes on for 200 ms.
- **v4** (2026-12-28): the setting "Tempo" kept the pitch wheel's value instead of the tempo, and "Sequence" kept the tempo as well. The default, Seq+Tempo, was right.

## Checked in the emulator
150 tries on the home and sequencer's pages, 1 to 6 steps, 3 to 90 ms apart, with the firmware's load timer and an unsteady contact in about a third of the steps: the right preset with the sequence kept 149 times, one step lost once. The sequence stays bit for bit, the sound is exactly the new preset. 700 random panel steps without the gesture behave as on the original. v4: 120 loads with all three settings, each keeps exactly what its name says.

## How it works
Before a preset is read, the current one is copied into a free place in the firmware's list of snapshots. Behind the reading, bytes `0x2ea`-`0xc2f` are copied back, with or without the tempo at `0x2ec`, before anything looks at the new preset.

| Address | Change |
|---|---|
| `0x081449e8`, `0x08144a40` | combination 0, first and later steps: browse |
| `0x08145500` | end of a combination: the pop-up |
| `0x0818f7a4` | Preset knob: loads while turning if it is pushed in |
| `0x081ad0b4` | load from the panel: remembers whether to keep the sequence |
| `0x081425ea`, `0x08142602` | before and behind the reading of a preset |
| `0x081226ac`, `0x081237bc` | memory, see [mods/README.md](../README.md) |
| `0x081bce00`-`0x081bd0ff` | appended: [mod.c](mod.c) |

```bash
python mods/008_keep_sequence/build.py <official-5.0.1-package>
python -I tools/build_mnf.py <official-5.0.1-package> mods/008_keep_sequence/patch.json <output>.mnf
```
