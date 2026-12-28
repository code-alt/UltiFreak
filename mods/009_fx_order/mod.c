// SPDX-License-Identifier: MIT
// Hold the FX slot button and turn FX Type: the effect moves to the next slot, with its
// knobs and the modulation assigned to it. Slot 4 takes part if mod 007 is installed.
#include "cm4.h"
#include "../007_fourth_fx_slot/slot4.h"

enum { ON, TYPE, KNOBS, COUNT = 6 }; // three knobs and the sub-type
static const uint8_t place[4][COUNT] = {{0, 1, 2, 3, 4, 5}, {9, 10, 11, 12, 13, 14}, {18, 19, 20, 21, 22, 23}, {6, 7, 15, 16, 24, 25}};
#define HOST 6 // mod 006: added effects lie in this type's band, told apart by their place in it

static uint32_t type_of(int32_t v) { return (uint32_t)(v * 13 + 6) >> 15; }

static void read(uint32_t slot, int32_t *v) {
  Params *f = FX;
  for (uint32_t i = 0; i < COUNT; i++) v[i] = f->c->get(f, place[slot][i]);
  if (slot < 3) return;
  uint32_t t = (uint32_t)v[TYPE] >> 3 & 31;
  if ((uint32_t)v[ON] >> 4 != SIGN || (uint32_t)v[TYPE] >> 8 != SIGN_TYPE) { // never used: leftovers
    v[ON] = v[TYPE] = v[5] = 0;
    v[2] = v[3] = v[4] = 16384;
    return;
  }
  v[ON] = v[ON] & 8 ? 32767 : 0;
  v[TYPE] = t > 15 ? (int32_t)((HOST << 15) + ((t - 16) << 11) + 1018) / 13 : (int32_t)(t * 32767 + 6) / 12;
}

static void write(uint32_t slot, int32_t *v) {
  Params *f = FX;
  if (slot > 2) {
    uint32_t t = type_of(v[TYPE]), p = (uint32_t)(v[TYPE] * 13 + 6) >> 11 & 15;
    if (t == HOST && p - 7 > 2) t = 16 + p; // 7 to 9: the stock effect itself
    v[TYPE] = (int32_t)(SIGN_TYPE << 8 | t << 3 | 4);
    v[ON] = (int32_t)(SIGN << 4 | (uint32_t)(v[ON] > 16383) << 3 | 4);
  }
  for (uint32_t i = 0; i < COUNT; i++) f->c->set(f, place[slot][i], v[i]);
}

// Modulation follows. A target is 0x2000 + the number of an FX value.
static void retarget(uint32_t id, uint32_t a, uint32_t b) {
  Params *s = SYNTH;
  uint32_t v = (uint32_t)s->c->get(s, id) & 0xffff, n = v & 0xfff;
  if (v >> 12 != 2) return;
  for (uint32_t i = KNOBS; i < COUNT; i++)
    if (n == place[a][i] || n == place[b][i]) {
      s->c->set(s, id, 0x2000 | (n == place[a][i] ? place[b][i] : place[a][i]));
      return;
    }
}

static void move(int direction) {
  const FourthSlot *four = fourth();
  Params *p = PANEL;
  uint32_t a = (uint32_t)(p->c->get(p, 5) * 3 + 1) >> 15, last = four ? 3 : 2;
  if (four && *four->shown) a = 3;
  if (a > last || a == (direction < 0 ? 0 : last)) return;
  uint32_t b = direction < 0 ? a - 1 : a + 1;
  int32_t x[COUNT], y[COUNT];
  read(a, x);
  read(b, y);
  if (a == 3 || b == 3) { // the vocoders do not fit into slot 4
    uint32_t t = type_of(a == 3 ? y[TYPE] : x[TYPE]);
    if (t == 11 || t == 12) {
      popup(" Vocoder: \nnot in slot 4");
      return;
    }
  }
  // an effect that is on goes to slot 4, which was off: that may be too much for the FX chip
  if ((b == 3 && x[ON] > 16383 && four->refuse()) || (a == 3 && y[ON] > 16383 && four->refuse())) return;
  write(b, x);
  write(a, y);
  for (uint32_t i = 87; i < 96; i++) retarget(i, a, b); // the matrix
  for (uint32_t i = 63; i < 71; i++) retarget(i, a, b); // the macros
  // show the slot it went to
  if (b == 3) four->next(p, 5);
  else {
    if (a == 3) p->c->set(p, 5, 0); // leaves slot 4
    p->c->set(p, 5, b == 2 ? 32767 : (int32_t)(b * 16384));
  }
  char t[] = " Moved to \nFX 1";
  t[14] = (char)('1' + b);
  popup(t);
}

typedef struct { uint16_t control; int16_t steps; } Turn;
USED void turn(uint32_t o, const Turn *e) {
  if (e->control != 26 || !HELD(FX_SLOT)) {
    FN(void, 0x0818d7d8, uint32_t, const Turn *)(o, e);
    return;
  }
  MEM->slot_used = 1;
  if (e->steps) move(e->steps);
}

// The slot button acts when released. Not after it was used for this.
USED void button(uint32_t o, const Button *b) {
  if (b->control == FX_SLOT) {
    uint32_t used = MEM->slot_used;
    MEM->slot_used = 0;
    if (used && !b->pressed) return;
  }
  FN(void, 0x08189000, uint32_t, const Button *)(o, b);
}
