# MiniFreak emulator

Plays a MiniFreak 5.0.1 firmware package, stock or modded, on a Windows PC. The page opens in the browser; everything runs and stays on the computer.

> Independent research, not affiliated with or endorsed by Arturia. The firmware is not included: put your own `.mnf` file into Downloads.

## Start
Double-click `MiniFreak emulator.bat`. It needs Python 3. The first start installs three Python packages into `%USERPROFILE%\.modfreak-emulator`; the first time with each firmware takes two to four minutes to translate it.

Play with the computer keyboard (Z row and Q row), the keys on the page or a MIDI keyboard. Drag a knob up or down (Shift = fine), or use the mouse wheel; double-click resets it. Each LFO has knobs for its amount on pitch and cutoff (two cells of the synth's matrix). With [mod 015](../../mods/015_envelope_shapes/README.md) in the package, the envelope has four more knobs. With MiniFreak V installed, its factory presets, wavetables and samples appear in the lists.

## How close is it?
| Part | How |
|---|---|
| Oscillators, envelopes, LFOs, modulation | the firmware's own audio code (CM7), translated to C |
| Notes, voices, type lists, knob names and values, starting values of each type | the firmware's own control code (CM4), run in Unicorn |
| Analog filter, VCA, output level | **a model**; tone and loudness are approximate |
| Digital effects, sequencer, arpeggiator, real screen graphics, microphone input | missing |

The translated audio code was compared with the original in Unicorn: 83 oscillator combinations with a note on and off, 2,656 audio blocks, all memory identical. Presets do not say which wavetable or sample they use, so it has to be chosen by hand.

## Files
| File | Contents |
|---|---|
| `recomp.py`, `runtime.h`, `runtime.c` | Thumb-2/VFP to C translator and its run-time part |
| `host.c` | runs the audio interrupt, filter model, 96 to 48 kHz |
| `engine.py` | start-up of both chips, shared memory, notes, parameters, texts |
| `server.py`, `index.html` | local web server (127.0.0.1 only) and the page |

`python -c "from engine import Synth"` in this folder gives scripts the same engine: `Synth(path)`, `.set(parameter, value)`, `.note(note, velocity, on)`, `.render(blocks)`. One block is 32 samples at 96 kHz. Addresses are for 5.0.1 only. Never commit the generated C or DLL files; they contain translated firmware.
