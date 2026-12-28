# Changelog

## Unreleased
**Emulator**
- "Open firmware" button, and drag and drop anywhere on the page
- firmware goes into `tools/emulator/firmware/` instead of Downloads; `.zip` files work too
- the first start shows its steps and the time so far
- clear messages for files that are not MiniFreak 5.0.1

## 1.0.0 (2026-12-28)
First release, for MiniFreak firmware 5.0.1.2787. Tested on a MiniFreak 37, not on a MiniFreak 49.

**Sound**
- 003: 13 new oscillators, 7 new effects for oscillator 1, and oscillator 1's wavetable, sample and granular engines on oscillator 2
- 004: all seven analog filter types
- 005: audio-rate LFOs, up to 784 Hz
- 006: Shimmer, Spring, Reverse, Cloud, Rotary, Tremolo and Tape
- 007: a fourth FX slot with modulation
- 015: delay, hold, fading or rising sustain, and delayed release for the envelope

**Playing and editing**
- 002: MIDI channel from the step buttons
- 008: keep the sequence when changing sounds
- 009: move effects between slots
- 010: compare with the stored sound
- 011: show when a knob is back at its stored value
- 012: transpose by semitones

**Screen, lights and menu**
- 001: wider volume bar on the oscillator page
- 013: light show on the matrix and step pads
- 014: mod settings and guide in the Utility menu

**Limits**
- With 007, slot 4 cannot be switched on if the set of effects is too heavy for the FX chip.
- MiniFreak V shows and plays stock types instead of the added oscillators and effects, and does not know the fourth slot.
- Going back to the official firmware works, also after the FX chip was changed (006, 007). Presets that use an added oscillator or effect load on the official firmware, but those sounds do not work there. Do not save over them on the official firmware if you want them back.

SHA-256 of the file with all mods:
`901b33850e3cd557eab0f07dd69ef2e3ef65c0fd2b0ad6c2920f4d9e52a56dc8`
