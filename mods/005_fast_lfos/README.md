# Mod 005: fast LFOs

> Independent research, not affiliated with or endorsed by Arturia. Arturia and MiniFreak are trademarks of Arturia; the firmware is © Arturia and is not included here. Flashing modified firmware is at your own risk and may void your warranty.

The **Rate** knob of both LFOs goes on behind 100: up to 784 Hz instead of 100 Hz. Fast LFOs turn vibrato into FM, tremolo into ring-like AM and filter wobble into growl.

**Status:** works on the device (2026-12-27). Also checked in the emulator with the original CM4 and CM7 code.

## Use
- **0 to 100** works and sounds as before.
- **Behind 100** the display shows the speed itself: 104 Hz, 110 Hz, 117 Hz ... 784 Hz. Each click is one semitone, tuned to the notes G#2 to G5 (440 Hz = A4).
- **100 is a soft stop:** turning quickly ends at 100. Wait a quarter of a second, then turn on.
- Works with Sync off. Tempo-synced rates are unchanged.
- The rate can still be modulated. From a fast setting it moves smoothly through 100 Hz in both directions, up to 784 Hz. From a normal setting it ends at 100 Hz as before, so existing presets do not change.

**To try it:** LFO 1 to Cutoff, wave Sine, some resonance, then turn Rate past 100. LFO 1 to Pitch gives FM; more amount also raises the note, as it does at 100 Hz on stock firmware.

**Playing FM in tune:** in the matrix, assign LFO 1 Rate to a column and set Keyboard to that column to 64. The speed then follows the keys, one semitone per key, above about 100 Hz (measured in the emulator: within 2 cents). Rate 262 Hz gives the pitch of the key itself (G#2 to G5), 523 Hz an octave above it (up to G4).

## Limits
- The highest speed is 784 Hz, also with keyboard tracking.
- The LFO is calculated 3000 times per second: 27 steps per cycle at 110 Hz, 4 at 784 Hz. Waves with edges (Saw, Square) get rougher towards the top, and side tones appear.
- **Official firmware and MiniFreak V** see a fast rate as almost 100 and play about 100 Hz.
- MIDI CC 85 and 87 and the matrix reach 100 at most from a normal setting.

- Not known: how much the synth's analog filter circuit smooths very fast changes of cutoff.

## Checked in the emulator
- All 36 steps of both LFOs, measured at the cutoff: within 0.01 % of the note.
- Rates 0 to 100: 120 random patches give the same voices and control voltages as the build without 005, bit for bit.
- Knob: every click up and down for both LFOs, the soft stop, texts of all other parameters unchanged.
- 150 random patches with changing fast rates: no invalid values. 2656 audio blocks with fast LFOs: memory identical to the original code run in Unicorn.

## How it works
Step k (1 to 36) is stored in the preset as `32768 - 4 * k`. Stock clicks only give 32439 (99) and 32767 (100), and none of the 1078 LFO rates in the preset files checked lies in between.

| Address | Change |
|---|---|
| CM4 `0x0818e1e4`, `0x0818e1f2` | Rate encoder: call `rate_turn` (steps, soft stop) |
| CM4 `0x0817abd4` | text of a value: `value_hook` writes the speed in Hz |
| CM4 `0x081226b0` | the heap ends 16 bytes earlier, room for the time of the last click |
| CM7 `0x0803f0f6`, `0x0803f1ec` | rate of LFO 1 and 2 with modulation: `lfo1_rate`, `lfo2_rate` mark fast ones |
| CM7 `0x0801afae` | rate to Hz: `rate_to_hz` |
| CM4 `0x081bb070`-`0x081bb19b`, CM7 `0x0808e000`-`0x0808e1a7` | appended code ([ui.s](ui.s), [audio.s](audio.s)) |

It combines with 001 to 004. After changing the source, run [build.py](build.py) to update `patch.json`.
