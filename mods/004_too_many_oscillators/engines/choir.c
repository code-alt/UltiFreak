// SPDX-License-Identifier: MIT
#include "voice.h"
// Choir
// Three saws plus breath noise through four vocal formants.
// Vowel: U O A E I. Voices: detune and slow drift. Breath: noise.
static const float drift[3] = {0.31f, 0.43f, 0.57f}; // Hz
static const float spread[3] = {0.0f, 1.0f, -0.87f};

static void choir_render(State *s, const float *in, float *out) {
  Ramp r;
  begin(s, &r);
  float e = s->k[1], air = s->k[2];
  float f0 = s->inc * SR;

  float a1[4], a2[4], a3[4], g[4];
  formants(s->k[0], f0, 1.0f, 1.0f, a1, a2, a3, g);
  float d[3], id[3];
  for (int n = 0; n < 3; n++) {
    float u = s->lfo[n] + drift[n] * (BLOCK / SR);
    if (u >= 1.0f) u -= 1.0f;
    s->lfo[n] = u;
    d[n] = clampf(s->inc * (1.0f + e * (0.0065f * spread[n] + 0.0025f * sinpi(2.0f * u - 1.0f))), 0.00001f, 0.2f);
    id[n] = 1.0f / d[n];
  }
  float side = 0.75f * clampf(e * 10.0f, 0.0f, 1.0f);
  float tone = 1.9f * (1.0f - 0.75f * air) / (1.0f + 0.6f * side), hiss = 2.6f * air;
  float *z = s->flt, low = s->low;
  float p0 = s->p[0], p1 = s->p[1], p2 = s->p[2];
  uint32_t rnd = s->rnd;
  // Loudness depends a lot on which harmonics meet a formant. Hold it steady:
  // measure the power, about 40 ms, and correct towards an RMS of 0.33.
  float pw = s->pw, g0 = s->gain;
  float g1 = pw > 0.0f ? clampf(0.33f / __builtin_sqrtf(pw), 0.15f, 3.0f) : 0.6f;
  if (g0 == 0.0f) g0 = g1;
  g1 = g0 + (g1 - g0) * 0.05f;
  s->gain = g1;
  float dg = (g1 - g0) * (1.0f / BLOCK), acc = 0.0f;
  for (int i = 0; i < BLOCK; i++) {
    p0 += d[0];
    if (p0 >= 1.0f) p0 -= 1.0f;
    float y = saw(p0, d[0], id[0]);
    if (side > 0.0f) {
      p1 += d[1];
      if (p1 >= 1.0f) p1 -= 1.0f;
      p2 += d[2];
      if (p2 >= 1.0f) p2 -= 1.0f;
      y += side * (saw(p1, d[1], id[1]) + saw(p2, d[2], id[2]));
    }
    y = y * tone + hiss * (float)(int32_t)noise(&rnd) * (1.0f / 2147483648.0f);
    low += (y - low) * 0.03f; // chest: a little of everything below 500 Hz
    float sum = 0.10f * low;
    sum += voice_filter(z, y, a1, a2, a3, g);
    acc += sum * sum;
    g0 += dg;
    out[i] = softclip(sum * g0);
  }
  acc *= 1.0f / BLOCK;
  s->pw = pw > 0.0f ? pw + (acc - pw) * 0.008f : acc + 0.02f;
  s->p[0] = p0; s->p[1] = p1; s->p[2] = p2; s->low = low; s->rnd = rnd;
}
