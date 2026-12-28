// SPDX-License-Identifier: MIT
// Shift + Octave: the keyboard moves by one semitone instead of an octave.
// Both Octave buttons together reset it, like the octave.
#include "cm4.h"

#define LIMIT 12

// The screen does not clean up behind a narrower pop-up. " Semi tones " and "    Octave    " are both
// 71 pixels wide, so each one covers the other.
static void show(int n) {
  char t[] = " Semi tones \n+12", *c = t + 13;
  int a = n < 0 ? -n : n;
  if (n) *c++ = n < 0 ? '-' : '+';
  if (a > 9) *c++ = '1', a -= 10;
  *c++ = (char)('0' + a);
  *c = 0;
  popup(t);
}

USED void octave(uint32_t ui, const char *text, int variant) {
  char t[40], *c = t;
  for (int i = 0; i < 4; i++) *c++ = ' ';
  while (*text && *text != '\n') *c++ = *text++;
  for (int i = 0; i < 4; i++) *c++ = ' ';
  while ((*c++ = *text++)) {}
  FN(void, 0x0817dfe4, uint32_t, const char *, int)(ui, t, variant);
}

// A combination of two buttons: 46 and 47 are Shift + Octave down and up, 48 and 49 both Octave buttons
USED int combination(const uint8_t *number) {
  if (*number - 46u > 3) return 0;
  if (*number > 47) return MEM->semitones = 0;
  int n = MEM->semitones + (*number == 47 ? 1 : -1);
  if (n > LIMIT) n = LIMIT;
  if (n < -LIMIT) n = -LIMIT;
  MEM->semitones = (int8_t)n;
  show(n);
  return 1;
}
__asm__(".global combo_hook\n.thumb_func\ncombo_hook:\n  push {r0, r1, r2, lr}\n  mov r0, r1\n  bl combination\n  cbz r0, 1f\n  pop {r0, r1, r2, pc}\n"
        "1:\n  pop.w {r0, r1, r2, lr}\n  push {r4, r5, r6, r7, lr}\n  ldrb r3, [r1]\n  ldr.w r12, =0x0818d325\n  bx r12\n.ltorg\n");

// key + 12 * octave -> note, in both places. Each key keeps its note until it is released.
USED const int8_t *const semitones = &MEM->semitones;
#define NOTE(NAME, R, TO) __asm__(".global " NAME "\n.thumb_func\n" NAME ":\n  push {r3}\n  ldr r3, =semitones\n  ldr r3, [r3]\n  ldrsb.w r3, [r3]\n" \
  "  adds " R ", #0x30\n  add " R ", r3\n  sxtb " TO ", " R "\n  pop {r3}\n  bx lr\n.ltorg\n");
NOTE("note_a", "r4", "r1")
NOTE("note_b", "r5", "r5")
