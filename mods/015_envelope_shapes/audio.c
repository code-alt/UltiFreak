// SPDX-License-Identifier: MIT
// Mod 015, audio core (CM7): delay, hold, sustain slope and release delay for the main envelope.
// Called 3000 times per second for each of the 12 envelopes, right before the firmware's own step.
#include <stdint.h>

#define PARAM(n) (((volatile int16_t *)0x2001aa34)[n]) // half of the stored value
#define VOICES 0x200023b8u
#define VOICE_SIZE 0x3e18u
#define FIRST 0x8a4u // first envelope in a voice; the second one (Para) follows 0xa8 bytes later
#define MESSAGE(n) ((volatile uint8_t *)(0x38000330u + 20 * (n))) // [0] key held
#define PEAK 0x7fff

enum { IDLE, HIGH, ATTACK, DECAY, SUSTAIN, RELEASE, RESET };
typedef struct {
  int16_t out;
  uint8_t state, x3[7];
  int16_t level;
  int32_t fine; // level with 16 more bits
  uint8_t x10[0x40];
  int16_t sustain; // 0x50
  uint8_t x52[4];
  int16_t release; // 0x56: the firmware sets it to PEAK when a release begins
  uint8_t x58[4];
  uint8_t mark; // 0x5c: 0 at a new note, counts to 5 in RESET, not used in other states. 0x80 = known here
} Envelope;
_Static_assert(__builtin_offsetof(Envelope, fine) == 0xc && __builtin_offsetof(Envelope, sustain) == 0x50 && __builtin_offsetof(Envelope, mark) == 0x5c, "layout");

enum { WAITING, RISING, HOLDING, DONE };
typedef struct {
  uint16_t count, over; // ticks in this phase, ticks since the key was released
  uint8_t phase, last;  // last = state one tick ago
  uint8_t kept, unused; // the key is up but the note goes on
} Shape;
#define SHAPE ((Shape *)0x2001b6d8u)    // 12, cleared at the start, see build.py
#define SLOPE ((uint32_t *)0x2001b738u) // 12: how far the sustain slope has come, up to 1 << 31

// 0 to 10 s, fine at the short end
static uint32_t ticks(uint32_t half) {
  uint32_t v = 2 * half;
  return (600 * v + 29400 * ((v * v >> 15) * v >> 15)) >> 15;
}

// -1: go on with the firmware's step, else the value of the envelope
__attribute__((used)) int32_t env_step(Envelope *e) {
  uint32_t delay = (uint16_t)PARAM(7), hold = (uint16_t)PARAM(8), slope = (uint16_t)PARAM(9), after = (uint16_t)PARAM(17);
  int known = e->mark & 0x80;
  if (!(delay | hold | slope | after) && !known) return -1;
  uint32_t state = e->state;
  if (state == RESET || state == HIGH) return -1;

  uint32_t at = (uint32_t)e - VOICES - FIRST, voice = at / VOICE_SIZE, second = at != voice * VOICE_SIZE;
  uint32_t n = voice + 6 * second;
  Shape *s = SHAPE + n;
  volatile uint8_t *pair = (volatile uint8_t *)(VOICES + voice * VOICE_SIZE + 0xdf4); // Para: 0 attack, 1 open, 2 release

  if (state == IDLE || state == RELEASE) {
    // The key was released (IDLE: at level 0). Keep the note as if it was still held?
    if (known && after && (state == RELEASE || !MESSAGE(n)[0])) {
      state = e->state = s->last;
      s->kept = 1, s->over = 0;
      if (*pair == 2) *pair = *(volatile int32_t *)(pair - 0x44) >= 0x3f000000; // its position, 0.5 = open
    } else {
      e->mark = 1;
      return -1;
    }
  } else if (!known) {
    e->mark = 0x80;
    s->count = 0, s->kept = 0, SLOPE[n] = 0;
    s->phase = state == ATTACK ? WAITING : DONE;
    s->last = (uint8_t)state;
  }
  if (s->kept) {
    if (MESSAGE(n)[0]) s->kept = 0; // legato: the next key takes over
    else if (s->over++ >= ticks(after)) {
      e->state = e->fine > 0 ? RELEASE : IDLE;
      e->release = PEAK;
      e->mark = 1;
      if (*pair < 2) { // the last of the two closes the pair, as the firmware does at a key release
        const Envelope *other = (const Envelope *)(second ? (uint32_t)e - 0xa8 : (uint32_t)e + 0xa8);
        if (other->state < ATTACK || other->state > SUSTAIN) *pair = 2;
      }
      return -1;
    }
  }

  uint32_t last = s->last;
  s->last = (uint8_t)state;
  if (state == ATTACK) {
    if (s->phase == WAITING) {
      if (s->count++ < ticks(delay)) { // what is left of the last note fades away quickly
        e->fine -= e->fine >> 5;
        if (e->fine < 0x10000) e->fine = 0;
        return e->level = (int16_t)(e->fine >> 16);
      }
      s->phase = RISING;
    }
  } else if (state == DECAY) {
    if (last == ATTACK) s->phase = HOLDING, s->count = 0;
    if (s->phase == HOLDING) {
      if (s->count++ < ticks(hold)) return e->level;
      s->phase = DONE;
    }
  } else if (state == SUSTAIN && slope) { // up to 0x1fff it falls to 0, from 0x2000 on it rises to the peak
    uint32_t y = (slope & 0x1fff) * 4, y2 = y * y >> 15, way = SLOPE[n];
    way += (30 + ((300 * y + 10000 * (y2 * y2 >> 15)) >> 15)) * 716;
    if (way > 0x7fffffff) way = 0x7fffffff;
    SLOPE[n] = way;
    int32_t f = (int32_t)(way >> 16), v = e->sustain;
    if (slope >= 0x2000) v = f == PEAK ? PEAK : v + ((PEAK - v) * f >> 15);
    else f = PEAK - f, v = v * (f * f >> 15) >> 15;
    e->level = (int16_t)v;
    e->fine = v << 16;
    return v;
  }
  return -1;
}

// From fast memory at 0x18d4: r6 = envelope + 0x34. On to 0x18e2 (the firmware's step for state r3),
// 0x1fc8 (unknown state) or 0x1ba0 (value r3 is ready). r0-r3, r12 and lr are free there: some states call functions.
__asm__(".syntax unified\n.thumb\n.text\n.global env_hook\n.thumb_func\nenv_hook:\n"
        "  sub.w r0, r6, #0x34\n  bl env_step\n  movs r2, #0\n  strb r2, [r6, #0x1f]\n"
        "  cmp r0, #0\n  bge 1f\n"
        "  ldrb r3, [r6, #-0x32]\n  movw r1, #0x18e3\n  cmp r3, #6\n  it hi\n  movwhi r1, #0x1fc9\n  bx r1\n"
        "1:\n  mov r3, r0\n  movw r1, #0x1ba1\n  bx r1\n");
