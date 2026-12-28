# SPDX-License-Identifier: MIT
"""The list of added engines. To add one: write engines/<file>.c, add a line here,
run build.py. To leave one out: delete its line. The order is the order on the
Type knob; values stored in presets do not depend on it.

place = (stock type whose band of values it shares, sixteenth of that band).
Never change the place of a published engine: presets store it. Free places:
osc 1 types 11-13 and osc 2 type 20, any sixteenth not used here or by the stock
value (7 / 8 / 9 for types 11 / 12 / 13, 11 for type 20). Neighbours in the list
need different pop-ups, or the display does not redraw while turning.

start = what the three knobs begin with after a preset load: percent, or one of the
named settings."""
from collections import namedtuple

Engine = namedtuple("Engine", "key file name knobs popup place start osc2 choices", defaults=(None, {}))

# Oscillators, behind Raster on osc 1. osc2 = value on osc 2, for the first seven.
OSCILLATORS = [
    Engine("SYNC", "hard_sync", "Hard Sync", ("Sync", "Shape", "Sub"), 6, (11, 1), (40, 0, 0), 30507),
    Engine("ORGAN", "organ", "Organ", ("Drawbars", "Percussion", "Drive"), 4, (12, 1), (45, 30, 10), 31637),
    Engine("STRINGS", "strings", "Strings", ("Octave", "Ensemble", "Bright"), 2, (13, 1), (35, 50, 55), 32767),
    Engine("EPIANO", "e_piano", "E-Piano", ("Tine", "Decay", "Bark"), 10, (11, 3), (40, 60, 35), 29800),
    Engine("PHASE", "phase_dist", "Phase Dist", ("Bend", "Wave", "Detune"), 7, (12, 3), (60, 0, 20), 30900),
    Engine("CHOIR", "choir", "Choir", ("Vowel", "Voices", "Breath"), 9, (13, 3), (50, 50, 15), 32000),
    Engine("CHIP", "chip", "Chip", ("Wave", "Arp", "Speed"), 1, (11, 5), ("50%", "Off", 40), 30000, {
        0: "12.5% 25% 50% Triangle Noise Metal",
        1: "Off Octave Fifth Major Minor Sus4 Maj7 Min7"}),
    Engine("FM4", "fm4", "4-Op FM", ("Patch", "Amount", "Decay"), 30, (12, 5), ("Bell", 50, 60), None, {
        0: "Bell Bass Brass Clav Glass Growl"}),
    Engine("CHORD", "chord_stack", "Chord Stack", ("Chord", "Voicing", "Shape"), 58, (11, 11), ("Major", "Close", 0), None, {
        0: "Octave Fifth Sus2 Sus4 Minor Major Min7 Dom7 Maj7 Min9 Maj9 Dim7",
        1: "Close 1st_Inv 2nd_Inv Open Wide Low_Root"}),
    Engine("MALLET", "mallet", "Mallet", ("Type", "Hardness", "Decay"), 56, (13, 13), ("Marimba", 50, 50), None, {
        0: "Marimba Vibes Kalimba Steel Glass Chimes"}),
    Engine("BLOWN", "blown", "Blown", ("Breath", "Body", "Air"), 31, (12, 12), (50, 50, 20)),
    Engine("BOWED", "bowed", "Bowed", ("Bow", "Position", "Body"), 5, (11, 13), (50, 40, 50)),
    Engine("DRUM", "drum", "Drum", ("Kit", "Tone", "Decay"), 13, (13, 5), ("Deep", 50, 50), None, {
        0: "Deep Punch Live Crunch Metal Toy"}),
]

# Effects on osc 1's sound, behind Destroy on osc 2. Retired places of type 20, not to be
# used again: 5 Crusher, 7 Ensemble, 6 Tape, 2 Octaver.
SEMITONES = " ".join("%+d" % x if x else "0" for x in range(-12, 13))
EFFECTS = [
    Engine("FOLD", "wavefolder", "Wavefolder", ("Fold", "Bias", "Tone"), 25, (20, 1), (35, 0, 100)),
    Engine("SHIFT", "freq_shift", "Freq Shift", ("Shift", "Feedback", "Time"), 22, (20, 3), (62, 0, 30)),
    Engine("VOWEL", "vowel", "Vowel", ("Vowel", "Focus", "Size"), 11, (20, 14), (50, 60, 50)),
    Engine("HARMO", "harmonizer", "Harmonizer", ("Voice 1", "Voice 2", "Balance"), 29, (20, 13), ("-12", "+7", 50), None, {
        0: SEMITONES, 1: SEMITONES}),
    Engine("RESONATOR", "resonator", "Resonator", ("Tuning", "Ring", "Tone"), 5, (20, 4), ("Octaves", 50, 50), None, {
        0: "Unison Octaves Fifth Minor Major Sus4 7th Metal"}),
    Engine("EROSION", "erosion", "Erosion", ("Freq", "Amount", "Noise"), 26, (20, 15), (60, 55, 50)),
    Engine("STUTTER", "stutter", "Stutter", ("Length", "Bend", "Fade"), 32, (20, 9), (50, 50, 0)),
]
