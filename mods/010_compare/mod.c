// SPDX-License-Identifier: MIT
// Shift + click on the Preset knob: the stored sound, and once more: the edited one.
// The edited sound waits in the firmware's own list of snapshots. Until it is back, or another
// sound is loaded, the panel does not change anything: edits would be lost with the next click.
#include "cm4.h"

enum { OCTAVE_DOWN = 40, OCTAVE_UP, HOLD, PLAY = 73, STRIPS_SEQ = 77, STRIPS_MACROS, STRIPS_WHEELS, STRIP_LEFT = 118, STRIP_RIGHT };
#define SEQUENCER 0x2000000u // page; there Hold writes a step

static int comparing(void) { // the stored sound is on, and the edited one is still the last snapshot
  Loader *l = LOADER;
  uint32_t n = l->snapshots;
  return n && MEM->comparing == n && MEM->compared == l->id && *(uint16_t *)l->snapshot[n - 1] == l->id;
}

static void compare(void) {
  Loader *l = LOADER;
  if (comparing()) {
    PresetMessage m = {0, 0, l->id};
    uint32_t x[2], n = l->snapshots - 1u;
    FW_ANNOUNCE(0x10000100, &m, x); // mutes the effects, as before every load
    FW_RESTORE(l, n);
    l->snapshots = (uint8_t)n; // it is the current sound again
    l->edited = 1;
    MEM->comparing = 0;
    popup("  Compare  \nEdited");
  } else if (l->edited) {
    FW_LOAD(l, l->id, PRESET, 1); // takes a snapshot first
    MEM->comparing = l->snapshots;
    MEM->compared = l->id;
    MEM->tell = 1;
  } else {
    popup("  Compare  \nNo edits");
  }
}

// The load comes a moment later. Behind it, in place of "strb r3, [r8, #4]"; the flags are those of cmp r4, #2
USED void loaded(void) {
  if (MEM->tell) popup("  Compare  \nSaved");
  else MEM->comparing = 0; // any other load ends it, also the same sound once more
  MEM->tell = 0;
}
__asm__(".global loaded_hook\n.thumb_func\nloaded_hook:\n  strb.w r3, [r8, #4]\n  push {r3, lr}\n  bl loaded\n  cmp r4, #2\n  pop {r3, pc}\n");

USED void button(uint32_t o, const Button *b) {
  if (b->control == PRESET) {
    if (b->pressed) {
      if ((MEM->click = HELD(SHIFT))) return;
    } else if (MEM->click) {
      MEM->click = 0;
      compare();
      return;
    }
  }
  FN(void, 0x0818f300, uint32_t, const Button *)(o, b);
}

// ---- the lock. Everything on the panel comes in through five functions: knob, press, release, touch, turn.
// What only plays goes on: Octave, Hold, Play, the strips as wheels and macros, and choosing another sound.
// A moved macro does change the stored sound, but only until the next Shift + click.
static int plays(uint32_t control) {
  switch (control) {
    case PRESET_KNOB: case PRESET: case SHIFT: case OCTAVE_DOWN: case OCTAVE_UP: case STRIPS_SEQ: case STRIPS_WHEELS: return 1;
    case STRIPS_MACROS: return !HELD(SHIFT); // with Shift: the macro editor
    case PLAY: return PANEL->c->get(PANEL, 13) != 16384; // Rec is waiting: Play would start to record
    case HOLD: return !(WORD(0x1000bf40) & SEQUENCER);
    case STRIP_LEFT: case STRIP_RIGHT: return PANEL->c->get(PANEL, 17) * 3 + 1 < 65536; // 0 wheels, 1 macros, 2 sequencer
  }
  return 0;
}
// 1 = the firmware does not get to see it
USED int stop(uint32_t control, int32_t value, uint32_t way) {
  enum { MOVE, PRESS, RELEASE, TOUCH };
  uint32_t *held = &MEM->locked[control >> 5 & 3], bit = 1u << (control & 31);
  if (way == RELEASE || (way == TOUCH && !value)) { // follows its press
    uint32_t was = *held & bit;
    *held &= ~bit;
    return was != 0;
  }
  if (!comparing() || plays(control)) return 0;
  if (way != MOVE) *held |= bit;
  if (way != TOUCH) popup("  Compare  \nLocked");
  return 1;
}
#define GATE(name, way, first, rest) \
  __asm__(".global " name "\n.thumb_func\n" name ":\n  push {r0, r1, r2, lr}\n  mov r0, r1\n  mov r1, r2\n  movs r2, #" way "\n  bl stop\n  cmp r0, #0\n" \
          "  pop.w {r0, r1, r2, lr}\n  it ne\n  bxne lr\n  " first "\n  movw r12, #:lower16:" rest " + 1\n  movt r12, #:upper16:" rest "\n  bx r12\n")
GATE("knob_gate", "0", "push {r4, r5, r6, r7, lr}\n  cmp r1, #0xb5", "0x08144080");
GATE("press_gate", "1", "push.w {r4, r5, r6, r7, r8, lr}", "0x081453dc");
GATE("release_gate", "2", "push {r4, r5, r6, r7, lr}\n  cmp r1, #0xb5", "0x08145498");
GATE("touch_gate", "3", "push {r4, r5, r6, r7, lr}\n  cmp r1, #0xb5", "0x08144148");
GATE("turn_gate", "0", "push {r4, r5, r6, r7, lr}\n  cmp r1, #0xb5", "0x081449a0");
