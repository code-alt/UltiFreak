// SPDX-License-Identifier: MIT
// How the fourth FX slot is stored, for both chips. A preset value is 0 to 32767; the FX
// chip receives it doubled, give or take 3.
//
//   value 6    SIGN (11 bits), on/off (1 bit), 4
//   value 7    SIGN_TYPE (7 bits), type (5 bits), 4
//   15, 16, 24, 25    time, intensity, amount, sub-type
//
// type: 0-12 as in the firmware, 16 + place for the added effects (see effects.py).
// The 4 is the middle of a step, so that small rounding does no harm.
// Never change this: presets store it.
#define SIGN 0x2d5u
#define SIGN_TYPE 0x3du
