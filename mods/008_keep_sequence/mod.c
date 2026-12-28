// SPDX-License-Identifier: MIT
// Push the Preset knob in and turn it: the next sound, but the same sequence and tempo.
// Mod 014 has a setting to keep only one of them.
#include "cm4.h"

#define copy FN(void *, 0x0812c7d0, void *, const void *, uint32_t) // memcpy
#define FW_SHOW FN(void, 0x0818f680, uint32_t, uint32_t)             // name and number on the home screen

// The firmware knows "push and turn" as combination 0 and cancels the click itself, but uses it only
// for the cursor in names. The first step and the later ones arrive in two places.
#define HOME 0x8u
#define SEQUENCER 0x2000000u // loading closes this page
typedef struct { uint8_t combination, x; uint16_t control; uint8_t taken; } Combination;
typedef struct { uint16_t control; int16_t steps; } Turn;
static int turned(uint32_t layers, const Combination *c) {
  uint32_t shown = WORD(layers + 0x538);
  if (c->combination || c->control != PRESET_KNOB || !(shown & (HOME | SEQUENCER))) return 0;
  Turn t = {PRESET_KNOB, VALUE(PRESET_KNOB)};
  MEM->turned = 1, MEM->turned_at = NOW;
  FN(void, 0x0818fc10, uint32_t, const Turn *)(layers + 0x320, &t);
  return 1;
}
USED void first(uint32_t o, Combination *c) {
  if (!turned(o + 0x60, c)) FN(void, 0x081431b8, uint32_t, Combination *)(o, c);
}
USED void next(uint32_t layers, const Combination *c) {
  if (!turned(layers, c)) FN(void, 0x08143f14, uint32_t, const Combination *)(layers, c);
}
USED void release(uint32_t o, const Combination *c) {
  if (!c->combination && MEM->turned) {
    MEM->turned = 0, MEM->turned_at = NOW;
    uint32_t k = setting(KEEPS);
    popup(k == BOTH ? "Seq + Tempo\nKept" : k == SEQUENCE ? "  Sequence  \nKept" : "    Tempo    \nKept");
  }
  FN(void, 0x08163df0, uint32_t, const Combination *)(o, c);
}

// The knob's contact may open for a moment while it is turned, so it counts as pushed a little longer
static int pushed(void) { return NOW - MEM->turned_at < 200; }

// "Click To Load": with the knob pushed in, turning loads at once
USED int32_t browse(Params *settings, uint32_t id) { return pushed() ? 0 : settings->c->get(settings, id); }

// Every load that starts at the panel
USED void load(Loader *l, uint32_t id, uint32_t control, uint32_t snapshot) {
  MEM->keep = pushed();
  // The next click counts from the preset shown. Without this, quick clicks before the reading (30 ms) are lost.
  if (MEM->keep) FW_SHOW(0, id);
  else if (MEM->kept) l->edited = 1; // the kept sequence would be lost now: the firmware takes a snapshot
  MEM->kept = 0;
  FW_LOAD(l, id, control, snapshot);
}

// Just before and after the stored preset is read. The old one waits in a free snapshot.
USED void before(void) {
  Loader *l = LOADER;
  MEM->keeping = MEM->keep;
  MEM->keep = 0;
  if (!MEM->keeping) return;
  if (l->snapshots > 3) FW_SNAPSHOT(l), l->snapshots = 3; // drops the oldest
  copy(l->snapshot[l->snapshots], PRESET_NOW, 0xd60);
}
USED void after(void) {
  if (!MEM->keeping) return;
  const uint8_t *old = LOADER->snapshot[LOADER->snapshots];
  uint32_t k = setting(KEEPS);
  uint16_t *tempo = (uint16_t *)(PRESET_NOW + 0x2ec), t = k == SEQUENCE ? *tempo : *(const uint16_t *)(old + 0x2ec);
  if (k != TEMPO) copy(PRESET_NOW + 0x2ea, old + 0x2ea, 0xc30 - 0x2ea); // settings, steps, automation
  *tempo = t; // lies in the middle of the settings
  MEM->kept = 1;
}
__asm__(".global read_hook\n.thumb_func\nread_hook:\n  push.w {r0, r1, r2, r3, r12, lr}\n  bl before\n  pop.w {r0, r1, r2, r3, r12, lr}\n"
        "  add.w r6, r6, #0x1b0\n  bx lr\n");
__asm__(".global ready_hook\n.thumb_func\nready_hook:\n  strh.w r5, [r8, #6]\n  push.w {r0, r1, r2, r3, r12, lr}\n  bl after\n"
        "  pop.w {r0, r1, r2, r3, r12, pc}\n");
