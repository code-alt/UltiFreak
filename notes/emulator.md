# Findings from the emulator (5.0.1, 2026-12-26)

## Start-up and audio interrupt (CM7)
- Start-up `0x08007f94` calls the constructors `0x080617b8` (mod 004 replaces this call), then `main` = `0x08007dec`. `main` calls `0x0805e4fc`, which reaches the audio set-up **`0x08035128`**. Without it, engines start with bad state.
- Audio interrupt `0xfc` (ITCM), 32 samples at 96 kHz, so 3000 per second. It reads the DMA counter **`0x40020414`** to choose the half of its double buffers: 0x61 to 0x11f = first half, otherwise second. The parameter copies alternate the same way, and "changed" flags come from comparing the two. A constant counter makes some parameters look changed in every block, which restarts the phases of SuperWave and Basic Waves.
- Finished voices: six pointers at `0x20000018`, 32 floats each.

## Shared memory (`0x38000000`)
| Offset | Contents |
|---|---|
| `0x00c + 2n` | synth parameter n, value / 2 |
| `0x1cc` | modulation matrix, 0x164 bytes |
| `0x330 + 20n` | 12 voice messages; byte 0 on/off, 1 note, 3 velocity, 7 event (cleared by the CM7) |
| `0x440 + 0x30v` | voice v: cutoff, resonance, level, VCA (floats 0 to 1) |

CM4: note router `0x081601dc(0x10008bb4, {note, velocity, on})`.

## Wavetable and sample memory
Descriptor `0x2001b1e4`: length, address, ready byte, then the address of the chip's own buffer (`0x5f000` = 389,120 bytes).
- Wavetable: 32-bit values, full scale, 512 per cycle; length in bytes. MiniFreak V stores them as 24-bit little endian.
- Sample: 16-bit. MiniFreak V stores 12-bit: bytes `a b c` = `a<<4 | c&15`, `b<<4 | c>>4`.
- The length is only read when the type changes.

## Search for hidden settings
Every synth parameter without a panel knob was changed while notes played, with four oscillator pairs in the stock firmware, and compared with the menu tables.

- **No effect at all** (these were also tried with each of the 24 oscillator 1 types)**:** Opt 1-3 of both oscillators, Osc Mix Non-Lin (194), LFO Loop (52, 59), 206, Filter FM (207), Pan (208), 209-223. They are leftovers or belong to other models; there is nothing behind them to unlock.
- **Works:** everything else that made a difference has a menu entry, a Shift function or is a modulation destination (Pitch 1 and Pitch 2, 196/197: an offset of up to 24 semitones per oscillator).
- Limits of the test: one patch with two notes per pair, no effects chip.

## Room that is really unused, and a flaw
- **LFO speed:** the stock maximum is 100 Hz, but LFOs, cutoff, resonance and VCA are calculated 3000 times per second. Mod 006 uses this for LFOs up to 784 Hz.
- **Starting values of added types (mod 004 v1):** the CM4 remembers three knobs per stock type, so the added types shared the knobs of the stock type whose band they use, and osc 2's sample engines began with zeros (Sample: Length -100). Fixed in version 2.

## Voices: what limits the polyphony (2026-12-27)
Measured in the emulator with mods 002 to 007. Instructions per audio interrupt; at an assumed 480 MHz there are 160,000 cycles for one.

- **Six is hardware:** there are six analog filters and VCAs, and the CM7 delivers six voices.
- **Twelve notes in Para:** the shared memory has 12 note messages, and osc 2's place in each voice plays the second note.
- **Load, Para with 12 notes:** 73,600 (Hit Grains) to 126,000 (Noise); SuperWave and Harmo 120,000. Not all types were measured.
- **Load, 6 voices:** up to 120,000 (Noise + Noise). One Basic Waves oscillator costs about 2,800 per voice, Noise about 6,500.
- **Two oscillators on 12 notes** would take about 115,000 with Basic Waves and 204,000 with Noise, so not in general.
- **Allocation** is good already: released voices first, and Oldest spares the lowest held note. Settings: Poly Steal Mode (Oldest, Lowest Velo, None).
- **Weak point of Para:** a pair shares one cutoff, and the newest note's envelope drives it. In a test the 7th note moved the cutoff of the held 1st note from 0.20 to 0.97.
- **Possible mod:** a digital filter per note in Para, with the analog filter behind it. The 4-pole prototype costs 1,890 per note, 22,700 for 12: 149,000 with Noise. A 2-pole filter should cost about half (not measured).
