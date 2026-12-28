// SPDX-License-Identifier: MIT
// Strings
// Octave: 16'+8', 8', 8'+4', 4'. Ensemble: three moving delays. Bright: low-pass.
static const float mix16[4] = {0.75f, 0.0f, 0.0f, 0.0f};
static const float mix8[4] = {0.75f, 1.0f, 0.75f, 0.15f};
static const float mix4[4] = {0.0f, 0.0f, 0.75f, 1.0f};

static inline float lerp4(const float *t, float x) {
  int a = (int)x;
  return t[a] + (t[a + 1] - t[a]) * (x - (float)a);
}

static void strings_render(State *s, const float *in, float *out) {
  Ramp r;
  begin(s, &r);
  float *dl = delay_of(s);
  float x = s->k[0] * 2.9999f;
  float a16 = lerp4(mix16, x), a8 = lerp4(mix8, x), a4 = lerp4(mix4, x);
  float d1 = s->inc * 0.5f, d2 = s->inc, d4 = s->inc * 2.0f;
  a4 *= clampf((0.2f - d4) * 20.0f, 0.0f, 1.0f);
  float i1 = 1.0f / d1, i2 = 1.0f / d2, i4 = 1.0f / d4;
  float e = s->k[1];

  // cutoff 500 Hz to 20 kHz, following the note a little
  float c = clampf((500.0f / SR) * exp2f_(5.4f * s->k[2]) + d2, 0.0f, 0.24f) * 6.2832f;
  c = c / (1.0f + c);

  // ensemble: a slow and a fast wobble, three taps 120 degrees apart
  s->lfo1 += 0.63f * BLOCK / SR;
  if (s->lfo1 >= 1.0f) s->lfo1 -= 1.0f;
  s->lfo2 += 6.1f * BLOCK / SR;
  if (s->lfo2 >= 1.0f) s->lfo2 -= 1.0f;
  float t[3], dt[3];
  for (int n = 0; n < 3; n++) {
    float u = s->lfo1 + (float)n * 0.33333f, v = s->lfo2 + (float)n * 0.33333f;
    u = 2.0f * (u >= 1.0f ? u - 1.0f : u) - 1.0f;
    v = 2.0f * (v >= 1.0f ? v - 1.0f : v) - 1.0f;
    float target = 480.0f + (0.25f + 0.75f * e) * (150.0f * sinpi(u) + 11.0f * sinpi(v));
    t[n] = s->tap[n];
    dt[n] = (target - t[n]) * (1.0f / BLOCK);
    s->tap[n] = target;
  }
  float wet = 0.62f * e, dry = 1.0f - 0.8f * e;

  float p = s->sph, lp1 = s->lp1, lp2 = s->lp2;
  uint32_t w = s->w;
  for (int i = 0; i < BLOCK; i++) {
    p += d1;
    if (p >= 1.0f) p -= 1.0f;
    float p2 = 2.0f * p; if (p2 >= 1.0f) p2 -= 1.0f;
    float p4 = 2.0f * p2; if (p4 >= 1.0f) p4 -= 1.0f;
    float v = a8 * saw(p2, d2, i2);
    if (a16 != 0.0f) v += a16 * saw(p, d1, i1);
    if (a4 != 0.0f) v += a4 * saw(p4, d4, i4);
    lp1 += (v - lp1) * c;
    lp2 += (lp1 - lp2) * c;
    w = (w + 1) & (DELAY - 1);
    dl[w] = lp2;
    float sum = 0.0f;
    for (int n = 0; n < 3; n++) {
      t[n] += dt[n];
      uint32_t k = (uint32_t)t[n];
      float fr = t[n] - (float)k;
      float a = dl[(w - k) & (DELAY - 1)], b = dl[(w - k - 1) & (DELAY - 1)];
      sum += a + (b - a) * fr;
    }
    out[i] = softclip(0.62f * (dry * lp2 + wet * sum));
  }
  s->sph = p; s->lp1 = lp1; s->lp2 = lp2; s->w = w;
}
