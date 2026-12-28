# SPDX-License-Identifier: MIT
"""The list of added effects. To add one: write effects/<file>.c, add a line here, run
build.py. To leave one out: delete its line. The order is the order on the Type knob;
values stored in presets do not depend on it.

place = which sixteenth of Bit Crusher's band of type values selects it. Never change
the place of a published effect: presets store it. Free: 0, 6, 10, 14, 15. 3 was
Pitch Shift for a day. 8 is Bit Crusher itself, 7 and 9 stay free as a safety margin.

start = knobs 1 and 2 and Amount after a preset load, in percent.
show = how the display writes knob 1 and 2: see value_text() in ui.c.
icon = the pop-up animation, taken from a stock effect.
load = what it costs at most, in 1000 instructions per block of 16 samples. See LIMIT."""
from collections import namedtuple

Effect = namedtuple("Effect", "file name knobs place start show icon load")

EFFECTS = [
    Effect("shimmer", "Shimmer", ("Time", "Shimmer"), 1, (55, 50, 45), ("TIME", "PERCENT"), 0x14, 16.5),
    Effect("spring", "Spring", ("Decay", "Boing"), 12, (50, 60, 35), ("DECAY", "PERCENT"), 0x18, 6),
    Effect("reverse", "Reverse", ("Time", "Feedback"), 2, (70, 25, 50), ("PIECE", "PERCENT"), 0x16, 3),
    Effect("cloud", "Cloud", ("Size", "Scatter"), 4, (65, 40, 60), ("GRAIN", "PERCENT"), 0x1c, 5.25),
    Effect("rotary", "Rotary", ("Speed", "Drive"), 5, (25, 25, 100), ("SPEED", "PERCENT"), 0x15, 4.25),
    Effect("tremolo", "Tremolo", ("Rate", "Width"), 11, (70, 0, 80), ("HERTZ", "PERCENT"), 0x17, 1),
    Effect("tape", "Tape", ("Wobble", "Drive"), 13, (40, 35, 100), ("PERCENT", "PERCENT"), 0x19, 4.25),
]

# The stock effects, with their heaviest sub-type: Chorus, Phaser, Flanger, Reverb, Delay,
# Distortion, Bit Crusher, EQ3, Peak EQ, Multi Comp, SuperUnison, Vocoder Self, Vocoder Ext
STOCK_LOADS = [12, 4.5, 7.5, 18, 6, 11, 3, 5, 5.25, 32.75, 23.25, 35.25, 34]
# The most the panel offers with slot 4 on, set by what happened on the device (2026-12-28):
#   works     Multi Comp + Vocoder Self + 2 Chorus (92), 2 Shimmer + Vocoder Self + SuperUnison (91.5)
#   locks up  Multi Comp + Vocoder Self + 2 Shimmer (101) or + SuperUnison + Chorus (103.25),
#             and reported for Multi Comp + SuperUnison + Vocoder Self (91.25) + "any" fourth
LIMIT = 92
