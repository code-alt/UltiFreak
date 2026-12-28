// SPDX-License-Identifier: MIT
// Erosion
// Shakes osc 1's sound in time, thousands of times per second: glassy side tones,
// hiss and digital dirt that follow the playing. Freq: 100 Hz to 10 kHz. Amount.
// Noise: from a sine to noise around the same frequency.
#define ER_LEN 256
typedef struct { uint32_t w, ph, rnd; float z[2], lp, freq; } Erosion;

static void erosion_render(State *s, const float *in, float *out) {
  Ramp r;
  begin(s, &r);
  PRIV(Erosion, v);
  float *dl = pool_of(s);
  if (!v->rnd) v->rnd = s->rnd | 1u;
  float hz = 100.0f * exp2f_(6.64f * s->k[0]);
  uint32_t dp = (uint32_t)(hz * (4294967296.0f / SR)), ph = v->ph, w = v->w;
  float g = 3.14159265f * hz / SR;
  g = g * (1.0f + g * g * 0.4f); // about tan
  // the same strength at every frequency: fast shaking needs less way
  float way = 1.0f / (0.4f + 0.0022f * hz), amt = r.k[1], damt = r.dk[1], n = r.k[2], dn = r.dk[2];
  for (int i = 0; i < BLOCK; i++) {
    amt += damt; n += dn;
    w = (w + 1) & (ER_LEN - 1);
    dl[w] = in[i];
    ph += dp;
    float si = sinpi((float)(int32_t)ph * (1.0f / 2147483648.0f));
    float no = clampf(band(v->z, white(&v->rnd), g, 0.7f) * v->freq, -1.6f, 1.6f);
    float d = 60.0f + 58.0f * clampf(amt * amt * way * (si + (no - si) * n) * 8.0f, -1.0f, 1.0f);
    uint32_t k = (uint32_t)d;
    float a = dl[(w - k) & (ER_LEN - 1)];
    out[i] = a + (dl[(w - k - 1) & (ER_LEN - 1)] - a) * (d - (float)k);
  }
  v->ph = ph; v->w = w;
  v->freq = 0.62f / __builtin_sqrtf(g); // the narrower the band, the less noise gets through
}
