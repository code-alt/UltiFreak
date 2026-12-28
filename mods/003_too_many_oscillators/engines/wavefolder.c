// SPDX-License-Identifier: MIT
// Wavefolder
// Fold: drive into a sine folder. Bias: asymmetry. Tone: low-pass.
static inline float folded(float t) { // minus the integral of sin(2 pi t), t in turns
  t -= (float)(int)t;
  return sine32(((uint32_t)(int32_t)(t * 2147483647.0f) << 1) + 0x40000000u);
}
static inline float folding(float t) {
  t -= (float)(int)t;
  return sine32((uint32_t)(int32_t)(t * 2147483647.0f) << 1);
}

static void fold_render(State *s, const float *in, float *out) {
  Ramp r;
  begin(s, &r);
  float g0 = 0.2f * exp2f_(4.6f * r.k[0]), g1 = 0.2f * exp2f_(4.6f * s->k[0]);
  float dg = (g1 - g0) * (1.0f / BLOCK), bias = 0.25f * r.k[1], db = 0.25f * r.dk[1];
  float c = clampf((400.0f / SR) * exp2f_(5.6f * s->k[2]), 0.0f, 0.24f) * 6.2832f;
  c = s->k[2] > 0.98f ? 1.0f : c / (1.0f + c);
  if (s->age == 0) { // just selected: start the averaging from rest
    s->age = 1;
    s->g1 = bias;
    s->g2 = folded(bias);
  }
  float last = s->g1, lf = s->g2, lp = s->lp1, dc = s->dc;
  float level = 0.75f - 0.2f * s->k[0];
  for (int i = 0; i < BLOCK; i++) {
    g0 += dg; bias += db;
    float t = clampf(in[i], -4.0f, 4.0f) * g0 + bias, f = folded(t), d = t - last, y;
    // averaging the curve between two samples keeps aliasing low
    if (absf(d) > 0.002f) y = (lf - f) * (1.0f / 6.2831853f) / d;
    else y = folding(0.5f * (t + last));
    last = t; lf = f;
    dc += (y - dc) * 0.0008f;
    lp += (y - dc - lp) * c;
    out[i] = level * lp;
  }
  s->g1 = last; s->g2 = lf; s->lp1 = lp; s->dc = dc;
}
