# Mod 003: Too many oscillators

> Independent research, not affiliated with or endorsed by Arturia. Arturia and MiniFreak are trademarks of Arturia; the firmware is © Arturia and is not included here. Flashing modified firmware is at your own risk and may void your warranty.

**One mod with every added engine:** 13 new oscillators, 7 new effects, and osc 1's nine sample engines on osc 2. Osc 1 grows from 24 to 37 types, osc 2 from 21 to 44. No stock type is replaced. It needs no other mod and can be combined with 001 and 002.

**Status:** version 1 works on the device (2026-12-26). Version 2 added starting values and a knob memory for every added type and was flashed together with mod 006. **Version 3** changes osc 2's effects: Harmonizer and Erosion are new, Crusher, Ensemble, Octaver and Tape are gone. It works on the device (2026-12-27).

## Type lists

| | Osc 1 | Osc 2 |
|---|---|---|
| Stock | 0-23 | 0-20 |
| New | 24-36: Hard Sync, Organ, Strings, E-Piano, Phase Dist, Choir, Chip, 4-Op FM, Chord Stack, Mallet, Blown, Bowed, Drum | 21-27, effects: Wavefolder, Freq Shift, Vowel, Harmonizer, Resonator, Erosion, Stutter |
| | | 28-36, from osc 1: Wavetable, Sample, Cloud Grains, Hit Grains, Frozen, Skan, Particle, Lick, Raster |
| | | 37-43: Hard Sync, Organ, Strings, E-Piano, Phase Dist, Choir, Chip |

## Oscillators

| Type | Wave | Timbre | Shape |
|---|---|---|---|
| Hard Sync | Sync: 0 to +3 octaves | Shape: saw to square | Sub: square, one octave down |
| Organ | Drawbars: morphs through 8 settings | Percussion at note on | Drive |
| Strings | Octave: 16'+8', 8', 8'+4', 4' | Ensemble: three moving delays | Bright |
| E-Piano | Tine: bell at the attack | Decay: 0.3 s to endless, shorter for high notes | Bark: growl at the attack |
| Phase Dist | Bend: sine to full shape | Wave: saw, square, pulse, resonance | Detune: second line |
| Choir | Vowel: U O A E I | Voices: detune and drift | Breath |
| Chip | Wave: 12.5%, 25%, 50%, Triangle, Noise, Metal | Arp: Off, Octave, Fifth, Major, Minor, Sus4, Maj7, Min7 | Speed: 8 to 64 steps per second |
| 4-Op FM | Patch: Bell, Bass, Brass, Clav, Glass, Growl | Amount: modulation depth | Decay: short to endless |
| Chord Stack | Chord: Octave, Fifth, Sus2, Sus4, Minor, Major, Min7, Dom7, Maj7, Min9, Maj9, Dim7 | Voicing: Close, 1st Inv, 2nd Inv, Open, Wide, Low Root | Shape: saw to square |
| Mallet | Type: Marimba, Vibes, Kalimba, Steel, Glass, Chimes | Hardness of the stick | Decay |
| Blown | Breath: soft to overblown | Body: thin like a sax to hollow like a clarinet | Air: breath noise |
| Bowed | Bow: pressure | Position: glassy to round | Body: size; violin in the middle, cello to the right |
| Drum | Kit: Deep, Punch, Live, Crunch, Metal, Toy | Tone: natural in the middle | Decay: natural in the middle |

E-Piano, 4-Op FM, Mallet and Drum decay by themselves, so use a long amp envelope. Blown and Bowed simulate a reed pipe and a string with delay loops, after the published waveguide designs known from the Synthesis ToolKit (Cook, Scavone).

**Drum:** the note picks the drum, the same in every octave:

| C | C# | D | D# | E | F | F# | G | G# | A | A# | B |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Kick | Rim | Snare | Clap | Cowbell | Low tom | Closed hat | Mid tom | Shaker | High tom | Open hat | Crash |

The octave from middle C has the natural pitch, each octave above or below tunes the kit by 4 semitones. A closed hat stops the open hats of all voices.

## Effects
They process osc 1's sound, like the stock filters and Destroy. **Osc 2's Volume is dry/wet.**

| Type | Wave | Timbre | Shape |
|---|---|---|---|
| Wavefolder | Fold | Bias: asymmetry | Tone |
| Freq Shift | Shift: down to the left, up to the right, up to 3 kHz; off in the middle | Feedback | Time of the feedback, 0.3 to 21 ms |
| Vowel | Vowel: U O A E I | Focus | Size: large to small throat, natural in the middle |
| Harmonizer | Voice 1: -12 to +12 semitones | Voice 2: -12 to +12 semitones | Balance: voice 1 to voice 2 |
| Resonator | Tuning: Unison, Octaves, Fifth, Minor, Major, Sus4, 7th, Metal; follows the note | Ring: 0.12 to 12 s | Tone |
| Erosion | Freq: speed of the fast delay wobble, 100 Hz to 10 kHz | Amount | Noise: from a clear tone to noise |
| Stutter | Length of one repeat, 5 to 115 ms | Bend: each repeat lower or higher; steady in the middle | Fade: none to quick |

Stutter keeps the start of each note and repeats it. At Fade 0 it repeats for as long as the note sounds.

Harmonizer stays within 6 cents. It works per voice, so chords stay clean.

**Removed in version 3**, because the FX slots do the same: Crusher (stock Bit Crusher), Ensemble (stock Chorus, Flanger, SuperUnison) and Tape (mod 006). Harmonizer replaces Octaver. Presets that use a removed effect play Destroy.

## Starting values and knob memory
Like the stock types, each added type begins with fitting knob positions (`start` in `engines.py`) and keeps what you set until the next preset is loaded. Osc 2's sample engines begin with osc 1's values. In version 1 the added types shared this memory with the stock type whose band they use: they began at zero, and Hard Sync, E-Piano, Chip, Chord Stack, Bowed and Bass all changed each other's knobs.

## Limits
- **MiniFreak V** does not know these types: it shows and plays a stock one instead. While an added engine is selected it cannot switch to the stock type whose band that engine uses; choose another type first, or use the encoder.
- **One wavetable or sample at a time**, as in stock. If osc 1 needs one, osc 1 decides and osc 2 plays the same; otherwise osc 2 decides. Wavetable on one side with Sample or grains on the other makes the second play the wrong kind of data.
- **Para mode:** osc 2 copies osc 1's engine, new ones included. Effects do nothing there, like the stock ones.
- **Copying an oscillator** rounds the type to the stock one. Modulating Type from the matrix can land between two engines and then plays the band's main engine.
- With official firmware, presets using these types fall back to a stock type.

## Files

| File | Content |
|---|---|
| `engines.py` | The list of engines: name, knob names, named settings, animation, place |
| `engines/*.c` | One file per engine |
| `core.h` | Shared state and helpers |
| `glue.c`, `vtables.h`, `engines.ld` | Connection to the audio core (CM7) |
| `ui.s`, `ui.ld` | Type lists, names, values, pop-ups (CM4) |
| `build.py` | Generates the tables, compiles, writes `patch.json` |

**To leave an engine out:** delete its line in `engines.py` and run `build.py`. **To add one:** write `engines/<file>.c` with one `<name>_render(State *s, const float *in, float *out)` that fills 32 samples, add a line, run `build.py`. The seven oscillators that osc 2 also has must stay first in the list and complete.

## How it works
- **Types:** the firmware has room for 24 and 30 types, but presets store the type as a value from 0 to 32767. Each type is a band of values of which stock uses one. The added engines use other values in the bands of Bass, SawX and Harm (osc 1) and Destroy (osc 2), plus osc 2's nine "Dummy" slots, 21 to 29. Code that is not patched sees the stock type. `place` in `engines.py` says where in the band an engine sits. **Never change the place of a published engine:** presets store it.
- **Dummy slots:** in stock they are complete second copies of osc 1's sample engines, used only in Para. CM7 `0x0801a01a` lets them play outside Para.
- **Audio core:** the start-up code's call at CM7 `0x08007f94` goes to `oscillators_init`. It gives ten stock engine objects per voice a new class table that passes everything on to the stock engine, unless an added one is selected. Engines make 32 mono floats per call at 96 kHz. Their memory is the unused part of the voice's own oscillator buffer.
- **Control core:** hooks in the Type encoders, knob names and values, pop-ups, type names, sample loading and its menus. All addresses are in `build.py`, `main()`.
- **Knob memory:** the firmware keeps three knobs per stock type in the object `0x1000b5dc` and resets them at start-up and before each preset (`0x0815c2c0`). Hooks there and in its listener (`0x0815c800`) use separate places for the added types. The 256 bytes of RAM are taken from the start of the CM4's heap: the word at `0x081226b4` moves it from `0x10013ef0` to `0x10013ff0`.
- **Saving:** MiniFreak V sends the type back rounded to the types it knows, which used to turn an added engine into another one after saving. The hook at CM4 `0x08166974` ignores such a value.

**Sizes:** CM7 46348 bytes at `0x08080d48` (81324 free). CM4 3136 bytes at `0x081b9d80` (1600 free before mod 004).

## Build
```bash
python3 -I tools/build_mnf.py <official-5.0.1-package> mods/003_too_many_oscillators/patch.json <output-folder>/minifreak_5_0_1_mod003.mnf
```
| Mods | SHA-256 | |
|---|---|---|
| 003 | `c6f61e46cdd902ebbbf427078143abd6d774dfc808ef1535d47bd15fdef6299c` | v3, emulator only |
| 001 + 002 + 003 | `099f429c1df234d927081f2870829cba2df453dd92c6d01b67fa41a7d36bf5af` | v3, emulator only |
| 001 + 002 + 003 + 004 | `c306f552159e4753bc3adb4a9fc4fdaebeb28daf7bc620963d82e91bbe648dc7` | v3, emulator only |
| 001 + 002 + 003 | `5d86e964eba7de4045d621c8931cae58f4f6783147013429fed8d3f41bcd3e5e` | v1, works on the device |

Only after changing the source: `pip install ziglang`, then `python3 mods/003_too_many_oscillators/build.py <official-5.0.1-package>`.

## Tested in the emulator (Unicorn, real CM4 and CM7 code)
- **Type lists, names, labels, values, named settings, pop-ups, menus, sample loading, save fix:** every type on both oscillators; no name missed while turning.
- **Knob memory (v2):** 6000 random type changes, knob turns and simulated preset loads, every knob as intended. With stock types only, the CM4's RAM is the same as with version 1 except for the start of the heap. The CM7 image is the same as in version 1.
- **Stock engines:** ten types of both oscillators bit-identical to earlier builds, which were compared with stock.
- **Tuning:** Blown in tune and sounding within 10 to 20 ms at 900 settings. Bowed within 14 cents, up to 17 cents at 1.9 kHz.
- **No invalid numbers** with random notes, knobs and switching on 6 voices.
- **Real audio interrupt:** 6 voices, Para on and off.
- **Version 3:** 6000 random type changes and knob turns, every knob remembered; 80 random patches with the effects, no invalid numbers. Harmonizer and Erosion cost about half of Freq Shift.
- **Cost** in instructions per 32 samples: Chord Stack, Choir and 4-Op FM 5500 to 5600, Freq Shift 5200, everything else below 5000. Stock Noise is about 6500 to 6900.

## Not covered
- Real CPU load, including caches and FX, was not measured. Heaviest pairs: Choir or Chord Stack into Freq Shift.

## Going back
Flash the official firmware the same way. If the device does not start: hold **Shift + Octave down** while switching on, then flash the official `.mnf` ([notes/recovery.md](../../notes/recovery.md)).
