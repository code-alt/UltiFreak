// SPDX-License-Identifier: MIT
// Connects the engines to the firmware. Ten stock engine objects per voice get a
// new class table whose methods hand over to the stock ones unless one of our
// engines is selected. Stock class tables: vtables.h
#include "vtables.h"

typedef void (*Process)(uint8_t *, const float *, float *);
typedef void (*Control)(uint8_t *);
typedef void (*Trigger)(uint8_t *, uint32_t);
typedef void (*SetFreq)(uint8_t *, float, float);
typedef void (*SetBuffer)(uint8_t *, uint8_t *, uint32_t);
typedef void (*SetKnob)(uint8_t *, uint32_t, uint32_t);
typedef void (*Render)(State *, const float *, float *);

// Which engine plays, by the place of the type value inside its band, in
// sixteenths: place[row][sixteenth], made by build.py from engines.py.
enum { B1_11, B1_12, B1_13, B2_20, B2_27, B2_28, B2_29 };
#include "tables.h" // engine numbers, renders[], place[][]; see build.py

// One stock engine object that also plays our engines.
typedef struct {
  uint32_t stock;     // its class table
  uint16_t voice_off; // object - voice
  uint8_t osc, type;  // where it lives
  uint8_t row;        // of place[]; 0xff: only in Para mode
  uint8_t para_type, para_row; // osc 1 type that uses it in Para mode, 0xff: none
} Host;

static inline const Host *host_of(uint8_t *o) { return (*(const Host ***)o)[15]; }
static inline uint8_t *voice_of(uint8_t *o, const Host *h) { return o - h->voice_off; }
static inline State *state_of(uint8_t *voice, const Host *h) {
  return (State *)(*(uint8_t **)(voice + (h->osc == 1 ? VOICE_BUF1 : VOICE_BUF2)) + 0x1000);
}
#define SLOT(h, n) (((const uint32_t *)(h)->stock)[(n) / 4])

static uint32_t engine(uint8_t *voice, const Host *h, uint32_t now) {
  uint32_t v, type, row;
  int para = voice[VOICE_PARA];
  if (h->osc == 1 || para) {
    type = h->osc == 1 ? h->type : h->para_type;
    row = h->osc == 1 ? h->row : h->para_row;
    v = *(volatile uint16_t *)(voice + VOICE_TYPE1) * 24u + 11u;
  } else {
    type = h->type;
    row = h->row;
    v = *(volatile uint16_t *)(voice + VOICE_TYPE2) * 30u + 14u;
  }
  if (row == 0xff) return STOCK;
  if (v >> 16 != type) return now; // about to change to another object
  return place[row][(v >> 12) & 15];
}

static void h_process(uint8_t *o, const float *in, float *out) {
  const Host *h = host_of(o);
  uint8_t *voice = voice_of(o, h);
  State *s = state_of(voice, h);
  uint32_t e = engine(voice, h, s->magic == MAGIC ? s->sel : STOCK);
  if (s->magic != MAGIC || e != s->sel) {
    reset(s, voice);
    s->sel = e;
  }
  if (e == STOCK) ((Process)SLOT(h, 0x8))(o, in, out);
  else renders[e](s, in, out);
  if (e == DRUM && s->choke_others) { // a closed hat stops the open hats of all voices
    s->choke_others = 0;
    for (uint32_t v = 0; v < NVOICES; v++) {
      for (uint32_t b = VOICE_BUF1; b <= VOICE_BUF2; b += VOICE_BUF2 - VOICE_BUF1) {
        uint8_t *p = *(uint8_t **)(VOICES + v * VOICE_SIZE + b);
        State *t = (State *)(p + 0x1000);
        if (p && t->magic == MAGIC && t->sel == DRUM && t->hit == OPEN) t->choke = 1;
      }
    }
  }
}

static void h_control(uint8_t *o) {
  const Host *h = host_of(o);
  uint8_t *voice = voice_of(o, h);
  State *s = state_of(voice, h);
  if (engine(voice, h, s->magic == MAGIC ? s->sel : STOCK) == STOCK) ((Control)SLOT(h, 0xc))(o);
}

static void h_trigger(uint8_t *o, uint32_t on) {
  const Host *h = host_of(o);
  ((Trigger)SLOT(h, 0x14))(o, on);
  if (on) {
    State *s = state_of(voice_of(o, h), h);
    s->perc = 1.0f;
    s->trig = 1;
  }
}

static void h_freq(uint8_t *o, float hz, float note) {
  const Host *h = host_of(o);
  state_of(voice_of(o, h), h)->hz = hz;
  ((SetFreq)SLOT(h, 0x18))(o, hz, note);
}

static void h_buffer(uint8_t *o, uint8_t *b, uint32_t size) {
  const Host *h = host_of(o);
  uint8_t *voice = voice_of(o, h);
  ((SetBuffer)SLOT(h, 0x20))(o, b, size);
  State *s = state_of(voice, h);
  reset(s, voice);
  s->sel = engine(voice, h, STOCK);
}

static void h_knob(uint8_t *o, uint32_t i, uint32_t x) {
  const Host *h = host_of(o);
  if ((i & 0xff) < 3) state_of(voice_of(o, h), h)->knob[i & 0xff] = (uint16_t)x;
  ((SetKnob)SLOT(h, 0x34))(o, i, x);
}

#define HOST(N, ...)                                                             \
  static const Host N##_h = {N##_VT, N##_VOICE_OFF, __VA_ARGS__};                \
  static const void *const N##_vt[] = {                                          \
    N##_HEAD, h_process, h_control, N##_10, h_trigger, h_freq, N##_1C, h_buffer, \
    N##_24, N##_28, N##_2C, N##_30, h_knob, N##_38, &N##_h};

HOST(A11, 1, 11, B1_11, 0xff, 0xff)
HOST(A12, 1, 12, B1_12, 0xff, 0xff)
HOST(A13, 1, 13, B1_13, 0xff, 0xff)
HOST(B12, 2, 12, 0xff, 11, B1_11)
HOST(B13, 2, 13, 0xff, 12, B1_12)
HOST(B14, 2, 14, 0xff, 13, B1_13)
HOST(B20, 2, 20, B2_20, 0xff, 0xff)
HOST(B27, 2, 27, B2_27, 0xff, 0xff)
HOST(B28, 2, 28, B2_28, 0xff, 0xff)
HOST(B29, 2, 29, B2_29, 0xff, 0xff)

static const void *const *const tables[] = {A11_vt, A12_vt, A13_vt, B12_vt, B13_vt, B14_vt, B20_vt, B27_vt, B28_vt, B29_vt};

// Called from Reset_Handler instead of the C++ constructor runner.
__attribute__((section(".entry"), used)) void oscillators_init(void) {
  ((void (*)(void))(0x080617b8 | 1))();
  for (uint32_t n = 0; n < sizeof tables / sizeof *tables; n++) {
    const void *const *vt = tables[n] + VT_HEAD_WORDS;
    const Host *h = vt[15];
    for (uint32_t v = 0; v < NVOICES; v++) {
      volatile uint32_t *o = (volatile uint32_t *)(VOICES + v * VOICE_SIZE + h->voice_off);
      if (*o == h->stock) *o = (uint32_t)vt;
    }
  }
}
