// SPDX-License-Identifier: MIT
// Connects the effects to the FX chip's firmware. Each of the three slots gets one
// object of its own that can be any of the added effects. The stock code treats it
// like its own effect objects: they all share one class table layout.
#define RAM 0x24068000u // the stock firmware leaves 0x24067228 and up to the stack unused
#define FW_ASSIGN ((void (*)(uint8_t *, void *))0x08014c0bu)                         // slot, effect object
#define FW_SELECT ((void (*)(uint8_t *, uint32_t, uint32_t, uint8_t *))0x08014c3bu) // the stock types
_Static_assert(sizeof(Fx) * 3 <= 0x13800, "runs into the stack");

#include "tables.h" // renders[], place[], HOST, SLOT4; see build.py

static void fx_nothing(Fx *s) { (void)s; }
static uint32_t fx_no(Fx *s) { (void)s; return 0; }

static void fx_clear(Fx *s) { // the firmware also calls this when it mutes for a new preset
  if (s->fresh) return; // nothing has played since the last time
  uint32_t *p = (uint32_t *)s->k, *e = (uint32_t *)(s + 1);
  while (p < e) {
    p[0] = p[1] = p[2] = p[3] = p[4] = p[5] = p[6] = p[7] = 0;
    p += 8;
    __asm__ volatile("");
  }
  s->fresh = 1;
}

static void fx_process(Fx *s, const float *const *in, float *const *out) {
  renders[s->effect](s, in[0], in[1], out[0], out[1]);
  s->fresh = 0;
}

static void fx_set(Fx *s, uint32_t i, uint32_t v) { if (i < 4) s->knob[i] = (uint16_t)v; }

static const void *const vtable[12] = {
  fx_nothing, fx_clear, fx_process, fx_nothing, fx_clear, fx_no, fx_no, fx_nothing, fx_set, fx_nothing, fx_nothing, 0};

#if SLOT4
// ---- the fourth slot, behind the other three
//
// Its settings travel in six values per preset that the firmware saves and sends but
// never uses (6, 7, 15, 16, 24, 25). Old presets hold leftovers there, so the first two
// carry a signature: see the top of slot4.h.
// Any stock effect exists three times or once; the fourth slot borrows a unit that no
// other slot is using. The added effects have a fourth unit of their own.
#include "../007_fourth_fx_slot/slot4.h"
#include <stddef.h>

typedef struct Unit Unit; // an effect object, stock or added
typedef struct {
  void (*a)(Unit *), (*clear)(Unit *), (*process)(Unit *, const float *const *, float *const *), (*b)(Unit *), (*c)(Unit *);
  uint32_t (*busy)(Unit *);
} UnitClass;
struct Unit { const UnitClass *c; };

typedef struct { // the first 36 bytes are laid out like a slot of the firmware
  uint32_t x0;
  volatile uint16_t knob[4]; // time, intensity, amount, sub-type
  uint16_t x1[2];
  volatile uint8_t changed[6];
  uint8_t x2[6];
  Unit *unit;
  uint8_t x3[4];
  volatile uint16_t sign, type;
  uint8_t now, loud; // now: type + 1, 0 = none. loud: it is being heard
  volatile uint8_t late; // blocks since the main loop last ran
  uint8_t out;           // too much for the chip: silent until something changes
} Slot4;
_Static_assert(sizeof(void *) != 4 || (offsetof(Slot4, changed) == 0x10 && offsetof(Slot4, unit) == 0x1c), "layout");

// Tightly coupled memory the stock firmware leaves unused. The start-up code clears it.
#define OWN ((Fx *)(0x20020000u - sizeof(Fx)))
#define S4 ((Slot4 *)0x20019a00u)
_Static_assert(sizeof(void *) != 4 || 0x20020000u - sizeof(Fx) >= 0x20019a00u + sizeof(Slot4), "too big");
#define FW_UPDATE ((void (*)(Slot4 *))0x08006d29u)                             // changed knobs -> effect
#define FW_OUTPUT ((void (*)(void *, float *const *, float *const *))0x08010d55u) // volume and limiter
#define FW_UNITS ((Unit *const *)0x2000f114u)                                  // [type * 3 + slot]
#define FW_MESSAGE 0x08009959u
#define FW_LOOP 0x08017c69u

static void use(Slot4 *d, Unit *u, uint32_t now) {
  Fx *o = OWN;
  o->vt = vtable;
  o->slot = 3;
  if (!d->unit) d->unit = (Unit *)o;
  FW_ASSIGN((uint8_t *)d, u ? u : (Unit *)o); // frees the old one, clears both
  if (u) ((uint8_t *)u)[4] = 1;               // taken
  d->now = u ? (uint8_t)now : 0;
}

// Entry in the firmware's table of message receivers
__attribute__((used)) uint32_t fx_message(void *o, uint32_t id, uint32_t v) {
  static const uint8_t to[] = {6, 7, 15, 16, 24, 25};
  Slot4 *d = S4;
  for (uint32_t i = 0; i < 6; i++) {
    if (to[i] != id) continue;
    if (i < 2) (&d->sign)[i] = (uint16_t)v, d->out = 0;
    else d->knob[i - 2] = (uint16_t)v, d->changed[i - 2] = 1;
  }
  return ((uint32_t(*)(void *, uint32_t, uint32_t))FW_MESSAGE)(o, id, v);
}

// The main loop, called over and over. It is the only place where the chip reads its messages,
// and it runs in the time the sound leaves over. Without any the chip would never learn that
// an effect was switched off or a preset loaded, and stay late until the power goes off.
// So slot 4 gives way when the loop has not run for 32 blocks (11 ms).
__attribute__((used)) void fx_loop(void) {
  S4->late = 0;
  ((void (*)(void))FW_LOOP)();
}

// Replaces the call of FW_OUTPUT
__attribute__((used)) void fx_slot4(void *m, float *const *in, float *const *out) {
  Slot4 *d = S4;
  uint32_t want = d->sign >> 4 == (SIGN << 1 | 1) && d->type >> 9 == SIGN_TYPE && !d->out ? (d->type >> 4 & 31) + 1u : 0;
  uint32_t settled = want == d->now;
  if (!settled && !d->loud) {
    Unit *u = 0;
    if (want > 16) {
      uint32_t n = place[want - 17];
      if (n) OWN->effect = (uint8_t)(n - 1), u = (Unit *)OWN;
    } else if (want) {
      Unit *const *t = FW_UNITS + (want - 1) * 3;
      if (want <= 11)
        for (uint32_t i = 0; i < 3 && !u; i++)
          if (!t[i]->c->busy(t[i])) u = t[i];
    }
    if (u || d->now) use(d, u, want);
  }
  if (d->now) {
    float b[4][16];
    const float *from[5] = {in[0], in[1], in[0], in[1], in[0]};
    float *to[4] = {b[0], b[1], b[2], b[3]};
    FW_UPDATE(d);
    for (uint32_t i = 0; i < 6; i++) d->changed[i] = 0;
    d->unit->c->process(d->unit, from, to);
    uint32_t on = settled; // the first block of a new effect stays silent
    float g = d->loud, step = ((float)on - g) * (1.0f / 16.0f); // fades over one block
    for (uint32_t i = 0; i < 16; i++) {
      g += step;
      for (uint32_t c = 0; c < 2; c++) in[c][i] += (b[c][i] - in[c][i]) * g;
    }
    d->loud = (uint8_t)on;
    if (++d->late > 32) d->out = 1;
  }
  FW_OUTPUT(m, in, out);
}

#endif

// Replaces the three calls of FW_SELECT. The type value lies in the manager.
__attribute__((section(".entry"), used)) void fx_select(uint8_t *mgr, uint32_t slot, uint32_t type, uint8_t *pending) {
#if SLOT4
  Slot4 *d = S4;
  d->out = 0;
  if (d->now && d->unit == FW_UNITS[type * 3 + slot]) d->loud = 0, use(d, 0, 0); // give it back, find another
#endif
  FW_SELECT(mgr, slot, type, pending);
  uint32_t n = place[(((uint16_t *)(mgr + 4))[slot] * 13u + 6u) >> 12 & 15];
  if (type != HOST || !n) return;
  Fx *s = (Fx *)(RAM + slot * sizeof(Fx));
  if (s->vt != vtable) s->fresh = 0; // the memory still holds anything
  s->vt = vtable;
  s->effect = (uint8_t)(n - 1);
  s->slot = (uint8_t)slot;
  FW_ASSIGN(mgr + 0x18 + 0x50 * slot, s);
}
