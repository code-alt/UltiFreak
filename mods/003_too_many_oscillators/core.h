// SPDX-License-Identifier: MIT
// Shared by all engines: one voice's state, pitch and knobs, small DSP helpers.
//
// An engine is one function: void name_render(State *s, const float *in, float *out).
// It makes BLOCK samples; effects read osc 1 from `in`. Its own data goes into
// PRIV(), long delay lines into pool_of(); both are zero when it is selected.
#pragma once
#include <stdint.h>

#define SR 96000.0f
#define BLOCK 32
#define VOICES ((uint8_t *)0x200023b8)
#define VOICE_SIZE 0x3e18
#define VOICE_PARA 0x3d58
#define VOICE_BUF1 0xa0  // working memory of osc 1
#define VOICE_BUF2 0x128 // and osc 2
#define VOICE_TYPE1 6    // type values, 0-65535
#define VOICE_TYPE2 8
#define NVOICES 6
#define MAGIC 0x4d463035u
#define DELAY 1024 // delay_of(): samples, power of two
#define POOL 2816  // pool_of(): all free working memory of an oscillator, in floats
#define SR2 48000.0f // half rate, enough for the string and pipe models
#define HALF (BLOCK / 2)

typedef struct {
  uint32_t magic;
  float hz;         // set by the stock code, kept by reset()
  uint16_t knob[4];
  float k[3];      // smoothed knobs, 0-1
  float inc;       // smoothed pitch, cycles per sample
  float mp, sp;    // hard sync: master and slave phase
  float next;      // one-sample delay of the band-limited steps
  float sub;       // sub square, +1 / -1
  float high;      // slave square: 0 = first half, 1 = second half
  float dc;        // DC blocker state
  uint32_t ph;     // organ phase at half the note pitch
  float amp[9];    // drawbar levels
  float perc;      // percussion envelope
  float sph;       // strings phase at half the note pitch
  float lp1, lp2;  // strings low-pass
  float lfo1, lfo2;
  float tap[3];    // ensemble delay times in samples
  uint32_t w;      // delay write position
  uint32_t sel;    // engine in use, see engine()
  uint32_t op[6];  // fm, drum, freq shift: phases
  float ap[32];    // freq shift: all-pass filters
  uint32_t trig;   // set at note on, cleared by the engine
  float e1, e2, e3;      // e-piano envelopes
  float g1, g2, g3;      // e-piano levels at the end of the last block
  float p[3], lfo[3];    // phases and drift: phase dist, choir, chip
  float flt[8], low;     // choir filters
  float pw, gain;        // choir level control
  uint32_t rnd;          // choir and chip noise
  float clk, hold;       // chip noise clock and level
  uint32_t step, wait;   // chip arpeggio
  uint32_t hit, age, choke, choke_others; // drum: which one, blocks since the start
  int oct;
  float em, hz0;         // drum: metal envelope, pitch at the start
  float priv[64];        // the newer engines' own data, see PRIV()
} State;
_Static_assert(sizeof(State) <= 0x400, "State runs into the pool");

#define PRIV(T, p) T *p = (T *)s->priv; _Static_assert(sizeof(T) <= sizeof(((State *)0)->priv), "too big")

static inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline float absf(float x) { return __builtin_fabsf(x); }

// 2^x for 0 <= x < 16
static inline float exp2f_(float x) {
  int i = (int)x;
  float f = x - (float)i;
  float m = 1.0f + f * (0.695976f + f * (0.224941f + f * 0.079083f));
  return m * (float)(1 << i);
}

// sin(pi * x) for -1 <= x <= 1
static inline float sinpi(float x) {
  float y = 4.0f * x * (1.0f - absf(x));
  return y + 0.225f * (y * absf(y) - y);
}

// Exact version (error about 1e-6), p = full turn in 32 bits
static float sine32(uint32_t p) {
  int32_t q = (int32_t)p;
  if (q > 0x40000000 || q < -0x40000000) q = (int32_t)(0x80000000u - p); // fold to +-90 degrees
  float x = (float)q * (3.14159265f / 2147483648.0f), x2 = x * x;
  return x * (1.0f + x2 * (-0.16666667f + x2 * (0.0083333310f + x2 * (-0.00019840874f + x2 * (2.7525562e-6f - x2 * 2.3889859e-8f)))));
}

static inline float softclip(float x) {
  x = clampf(x, -3.0f, 3.0f);
  float x2 = x * x;
  return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

// Residuals of a band-limited step of height 1 that happened t samples ago.
static inline float blep_now(float t) { return 0.5f * t * t; }
static inline float blep_next(float t) { t = 1.0f - t; return -0.5f * t * t; }

// Band-limited saw, phase p in 0-1, dt = phase step, idt = 1 / dt
static inline float saw(float p, float dt, float idt) {
  float v = 2.0f * p - 1.0f;
  if (p < dt) {
    float t = p * idt;
    v -= t + t - t * t - 1.0f;
  } else if (p > 1.0f - dt) {
    float t = (p - 1.0f) * idt;
    v -= t * t + t + t + 1.0f;
  }
  return v;
}

static inline float *delay_of(State *s) { return (float *)((uint8_t *)s + 0x1000); }
static inline float *pool_of(State *s) { return (float *)((uint8_t *)s + 0x400); } // contains delay_of()

static void reset(State *s, uint8_t *voice) {
  float *d = pool_of(s), hz = s->hz;
  uint32_t v = (uint32_t)(voice - VOICES) / VOICE_SIZE;
  uint32_t k01 = ((uint32_t *)s->knob)[0], k2 = ((uint32_t *)s->knob)[1];
  for (uint32_t i = 0; i < sizeof(State) / 4; i++) ((volatile uint32_t *)s)[i] = 0;
  for (uint32_t i = 0; i < POOL; i++) d[i] = 0.0f;
  s->sub = 1.0f;
  s->k[0] = -1.0f; // take the first knob values without a glide
  // every voice starts its ensemble somewhere else
  s->lfo1 = (float)v * 0.1547f;
  s->lfo2 = (float)v * 0.2873f;
  s->lfo2 -= (float)(int)s->lfo2;
  s->tap[0] = s->tap[1] = s->tap[2] = 480.0f;
  s->lfo[0] = s->lfo1;
  s->lfo[1] = s->lfo2;
  s->lfo[2] = 0.5f * (s->lfo1 + s->lfo2);
  s->p[1] = 0.37f;
  s->p[2] = 0.71f;
  s->rnd = 0x2545f491u + v * 0x9e3779b9u;
  s->trig = 1;
  s->hz = hz;
  ((uint32_t *)s->knob)[0] = k01;
  ((uint32_t *)s->knob)[1] = k2;
  s->magic = MAGIC;
}

// Pitch and knobs for this block; the caller ramps from the old to the new values.
typedef struct { float inc, dinc, k[3], dk[3]; } Ramp;

static void begin(State *s, Ramp *r) {
  float inc = clampf(s->hz * (1.0f / SR), 0.00001f, 0.2f);
  const uint16_t *p = s->knob;
  int first = s->k[0] < 0.0f;
  if (first) s->inc = inc;
  r->inc = s->inc;
  r->dinc = (inc - s->inc) * (1.0f / BLOCK);
  s->inc = inc;
  for (int i = 0; i < 3; i++) {
    float t = (float)p[i] * (1.0f / 65535.0f);
    if (first) s->k[i] = t;
    float n = s->k[i] + (t - s->k[i]) * 0.2f; // about 2 ms
    r->k[i] = s->k[i];
    r->dk[i] = (n - s->k[i]) * (1.0f / BLOCK);
    s->k[i] = n;
  }
}

#define TURN 683565275.6f // radians to 32-bit phase

static inline uint32_t noise(uint32_t *x) {
  uint32_t v = *x;
  v ^= v << 13;
  v ^= v >> 17;
  v ^= v << 5;
  return *x = v;
}

static inline uint32_t radians(float x) { return (uint32_t)(int32_t)(clampf(x, -3.1f, 3.1f) * TURN); }

static inline float band(float *z, float x, float g, float k) { // band-pass
  float a = 1.0f / (1.0f + g * (g + k));
  float v3 = x - z[1];
  float v1 = a * (z[0] + g * v3);
  float v2 = z[1] + g * v1;
  z[0] = 2.0f * v1 - z[0];
  z[1] = 2.0f * v2 - z[1];
  return v1;
}

// One block of an exponential decay. Returns the slope.
static inline float decay(float *e, float tau) {
  float a = *e;
  float b = a - a * clampf((BLOCK / SR) / tau, 0.0f, 0.6f);
  if (b < 0.00002f) b = 0.0f;
  *e = b;
  return (b - a) * (1.0f / BLOCK);
}

// Knob i as one of n settings
static inline uint32_t pick(const State *s, int i, uint32_t n) { return ((uint32_t)s->knob[i] * n) >> 16; }

// 2^x for -16 < x < 16
static inline float exp2s(float x) { return x < 0.0f ? 1.0f / exp2f_(-x) : exp2f_(x); }

// White noise, -1 to 1
static inline float white(uint32_t *x) { return (float)(int32_t)noise(x) * (1.0f / 2147483648.0f); }

// Osc 1 at half rate, and back up. `last` carries one sample to the next block.
static inline void down2(const float *in, float *x) {
  for (int i = 0; i < HALF; i++) x[i] = 0.5f * (in[2 * i] + in[2 * i + 1]);
}
static inline void up2(const float *x, float *out, float *last) {
  float a = *last;
  for (int i = 0; i < HALF; i++) {
    out[2 * i] = 0.5f * (a + x[i]);
    out[2 * i + 1] = a = x[i];
  }
  *last = a;
}

// Phase delay in samples of y += (x - y) * (1 - p) at w radians per sample
static inline float pole_delay(float p, float w) {
  float x = p * w / (1.0f - p * (1.0f - 0.5f * w * w));
  return x / (1.0f + 0.28f * x * x) / w;
}
