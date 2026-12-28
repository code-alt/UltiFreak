// SPDX-License-Identifier: MIT
// Shift + click on the Preset knob: the stored sound, and once more: the edited one.
// The edited sound waits in the firmware's own list of snapshots.
#include "cm4.h"

static void compare(void) {
  Loader *l = LOADER;
  uint32_t n = l->snapshots;
  if (l->edited) {
    FW_LOAD(l, l->id, PRESET, 1); // takes a snapshot first
    MEM->comparing = l->snapshots;
    MEM->compared = l->id;
    MEM->tell = 1;
  } else if (n && MEM->comparing == n && MEM->compared == l->id && *(uint16_t *)l->snapshot[n - 1] == l->id) {
    PresetMessage m = {0, 0, l->id};
    uint32_t x[2];
    FW_ANNOUNCE(0x10000100, &m, x); // mutes the effects, as before every load
    FW_RESTORE(l, n - 1);
    l->snapshots = (uint8_t)(n - 1); // it is the current sound again
    l->edited = 1;
    MEM->comparing = 0;
    popup("  Compare  \nEdited");
  } else {
    popup("  Compare  \nNo edits");
  }
}

// The load comes a moment later. Behind it, in place of "strb r3, [r8, #4]"; the flags are those of cmp r4, #2
USED void loaded(void) {
  if (MEM->tell) popup("  Compare  \nSaved");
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
