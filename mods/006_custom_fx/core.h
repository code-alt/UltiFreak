// SPDX-License-Identifier: MIT
// Shared by all effects on the FX chip: one slot's state, knobs, small DSP helpers.
//
// An effect is one function: void name_render(Fx *s, const float *l, const float *r,
// float *ol, float *or). It makes BLOCK stereo samples. Its own data goes into
// PRIV(), long delay lines into s->mem; both are zero when it is selected.
#pragma once
#include <stdint.h>

#define SR 48000.0f
#define BLOCK 16
#define MEM 12800 // samples per slot
// More delay memory: the chip's 64 KB for fast code, which the stock firmware never uses.
// Not cleared: never read what was not written before. Not from 0, that is a null pointer.
#define FAR_MEM 8176 // samples per slot
#ifdef __arm__
#define FAR(slot) ((Smp *)(0x40u + (slot) * (FAR_MEM * 2u)))
#else
static _Float16 far_mem[4][FAR_MEM];
#define FAR(slot) far_mem[slot]
#endif
// The sound arrives quietly: 0.05 to 0.1 is normal, the volume behind the effects adds
// up to 22 dB. LOUD brings it to the level the saturation curves are made for.
#define LOUD 5.0f
// Delay memory in 16-bit floating point: as fine for quiet tails as for loud chords
#ifdef __arm__
typedef __fp16 Smp;
#else
typedef _Float16 Smp; // tests on a PC
#endif

#define SMALL __attribute__((noinline)) // the flash is nearly full

typedef struct {
  const void *const *vt;             // class table, read by the stock code
  uint8_t busy, effect, slot, fresh; // busy: written by the stock code
  uint16_t knob[4];                  // 0-65535; [2] is Amount
  float k[3];                        // smoothed knobs, 0-1
  float priv[101];
  Smp mem[MEM];
} Fx;
_Static_assert(sizeof(void *) != 4 || (sizeof(Fx) - 16) % 32 == 0, "see fx_clear()");

#define PRIV(T, p) T *p = (T *)s->priv; _Static_assert(sizeof(T) <= sizeof(((Fx *)0)->priv), "too big")

static inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline float absf(float x) { return __builtin_fabsf(x); }

// 2^x for -16 < x < 16
SMALL static float exp2s(float x) {
  float a = absf(x);
  int i = (int)a;
  float f = a - (float)i;
  float m = (1.0f + f * (0.695976f + f * (0.224941f + f * 0.079083f))) * (float)(1 << i);
  return x < 0.0f ? 1.0f / m : m;
}

// sin(2 pi p), p in turns, any p >= 0; error about 0.001
SMALL static float sine(float p) {
  p -= (float)(int)p;
  float x = p < 0.5f ? 2.0f * p : 2.0f * p - 2.0f; // -1 to 1
  float y = 4.0f * x * (1.0f - absf(x));
  return y + 0.225f * (y * absf(y) - y);
}

static inline float softclip(float x) {
  x = clampf(x, -3.0f, 3.0f);
  float x2 = x * x;
  return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

static inline float smooth(float t) { return t * t * (3.0f - 2.0f * t); } // 0 to 1 without corners
static inline float wrap(float p) { return p >= 1.0f ? p - 1.0f : p < 0.0f ? p + 1.0f : p; }

SMALL static Smp put(float x) { return (Smp)clampf(x, -8.0f, 8.0f); }
#define GET(x) ((float)(x))
SMALL static float limit(float x) { return softclip(x * LOUD) * (1.0f / LOUD); }
SMALL static float white(uint32_t *r) { return (float)(int32_t)(*r = *r * 1664525u + 1013904223u) * (1.0f / 2147483648.0f); }

// Dry/wet for effects at half the sample rate: two samples from one pair y.
// Up to 50 % the effect is added, above that the original fades out.
SMALL static void half_out(float *last, const float *y, const float *l, const float *r, float *ol, float *or, int i, float a) {
  float wet = clampf(2.0f * a, 0.0f, 1.0f), dry = clampf(2.0f - 2.0f * a, 0.0f, 1.0f);
  ol[i] = dry * l[i] + wet * 0.5f * (last[0] + y[0]);
  or[i] = dry * r[i] + wet * 0.5f * (last[1] + y[1]);
  ol[i + 1] = dry * l[i + 1] + wet * y[0];
  or[i + 1] = dry * r[i + 1] + wet * y[1];
  last[0] = y[0];
  last[1] = y[1];
}

// Reads a delay line of n samples, d samples behind position w. Four points, 1 <= d <= n - 3
SMALL static float tap(const Smp *m, int n, int w, float d) {
  int i = (int)d;
  float f = d - (float)i;
  int a = w - i;
  if (a < 0) a += n;
  int z = a + 1 >= n ? 0 : a + 1, b = a ? a - 1 : n - 1, c = b ? b - 1 : n - 1;
  float ym = (float)m[z], y0 = (float)m[a], y1 = (float)m[b], y2 = (float)m[c];
  float c1 = 0.5f * (y1 - ym), c2 = ym - 2.5f * y0 + 2.0f * y1 - 0.5f * y2, c3 = 0.5f * (y2 - ym) + 1.5f * (y0 - y1);
  return ((c3 * f + c2) * f + c1) * f + y0;
}

// Two read heads take turns in a pitch shifter. A new one should continue the wave of
// the other, or the two cancel each other for some notes. This looks for how much
// further back it should start, 0 to SEEK - 1, so that it matches the other one.
// The search takes about 35,000 instructions. In one block that is too much next to
// Multi Comp or a vocoder: the chip was late and the sound popped. So it starts early,
// where both heads will be is known, and does a few places per block.
#define SEEK 640
#define SPAN 384
#define POINTS (SPAN / 16)
#define SEEK_LEAD 320 // samples from the start of a search to its use; it takes 17 blocks at most
typedef struct { int a, b, j, best, hi, step; float top; } Seek; // a, b: places in the line, newest point first
SMALL static void seek(Seek *q, const Smp *m, int n) {
  static const uint8_t gap[4] = {11, 17, 14, 22}; // uneven, or a tone in step with it is missed
  float a[POINTS];
  int p = q->a;
  for (int i = 0; i < POINTS; i++, p -= gap[i & 3]) {
    if (p < 0) p += n;
    a[i] = GET(m[p]);
  }
  for (int c = 0; c < 6 && q->step; c++) { // coarse, then finer around the best one
    float sum = 0.0f;
    p = q->b - q->j;
    for (int i = 0; i < POINTS; i++, p -= gap[i & 3]) {
      if (p < 0) p += n;
      float b = GET(m[p]);
      sum += b * (2.0f * a[i] - b); // the smaller the difference, the larger
    }
    if (sum > q->top) { q->top = sum; q->best = q->j; }
    q->j += q->step;
    if (q->j > q->hi) {
      int near = q->step > 2 ? 6 : 1;
      q->step = q->step > 2 ? 2 : q->step - 1;
      q->j = q->best > near ? q->best - near : 0;
      q->hi = q->best + near < SEEK ? q->best + near : SEEK - 1;
      q->top = -1e9f;
    }
  }
}

// Smoothed knob for this block, about 5 ms
SMALL static float knob(Fx *s, int i) {
  float t = (float)s->knob[i] * (1.0f / 65535.0f);
  if (s->fresh) s->k[i] = t;
  return s->k[i] += (t - s->k[i]) * 0.065f;
}

// Amount as a ramp over the block: *a at the first sample, returns the step
SMALL static float amount(Fx *s, float *a) {
  float old = s->fresh ? (float)s->knob[2] * (1.0f / 65535.0f) : s->k[2];
  float n = knob(s, 2);
  *a = old;
  return (n - old) * (1.0f / BLOCK);
}
