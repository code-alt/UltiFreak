# SPDX-License-Identifier: MIT
"""The list of added effects. To add one: write effects/<file>.c, add a line here, run
build.py. To leave one out: delete its line. The order is the order on the Type knob;
values stored in presets do not depend on it.

place = which sixteenth of Bit Crusher's band of type values selects it. Never change
the place of a published effect: presets store it. Free: 0, 6, 10, 14, 15. 3 was
Pitch Shift for a day. 8 is Bit Crusher itself, 7 and 9 stay free as a safety margin.

start = knobs 1 and 2 and Amount after a preset load, in percent.
show = how the display writes knob 1 and 2: see value_text() in ui.c.
icon = the pop-up animation, taken from a stock effect."""
from collections import namedtuple

Effect = namedtuple("Effect", "file name knobs place start show icon")

EFFECTS = [
    Effect("shimmer", "Shimmer", ("Time", "Shimmer"), 1, (55, 50, 45), ("TIME", "PERCENT"), 0x14),
    Effect("spring", "Spring", ("Decay", "Boing"), 12, (50, 60, 35), ("DECAY", "PERCENT"), 0x18),
    Effect("reverse", "Reverse", ("Time", "Feedback"), 2, (85, 25, 50), ("PIECE", "PERCENT"), 0x16),
    Effect("cloud", "Cloud", ("Size", "Scatter"), 4, (65, 40, 60), ("GRAIN", "PERCENT"), 0x1c),
    Effect("rotary", "Rotary", ("Speed", "Drive"), 5, (25, 25, 100), ("PERCENT", "PERCENT"), 0x15),
    Effect("tremolo", "Tremolo", ("Rate", "Width"), 11, (70, 0, 80), ("HERTZ", "PERCENT"), 0x17),
    Effect("tape", "Tape", ("Wobble", "Drive"), 13, (40, 35, 100), ("PERCENT", "PERCENT"), 0x19),
]
