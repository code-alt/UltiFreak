// SPDX-License-Identifier: MIT
// Resonator
// Osc 1 excites three strings tuned to the note. Tuning: which strings. Ring:
// how long they sound. Tone: dark to bright.
#define STRING (POOL / 3)
static const float string_ratio[8][3] = {
  {1.0f, 1.0025f, 0.9975f},     // Unison
  {1.0f, 2.0f, 0.5f},           // Octaves
  {1.0f, 1.498307f, 2.0f},      // Fifth
  {1.0f, 1.189207f, 1.498307f}, // Minor
  {1.0f, 1.259921f, 1.498307f}, // Major
  {1.0f, 1.334840f, 1.498307f}, // Sus4
  {1.0f, 1.498307f, 1.781797f}, // 7th
  {1.0f, 1.483f, 2.546f},       // Metal
};
typedef struct { uint32_t w; float d[3], lp[3], last, dc, level; } Resonator;

static void resonator_render(State *s, const float *in, float *out) {
  Ramp r;
  begin(s, &r);
  PRIV(Resonator, v);
  float *pool = pool_of(s), x[HALF], y[HALF];
  down2(in, x);
  for (int i = 0; i < HALF; i++) y[i] = 0.0f;
  const float *ratio = string_ratio[pick(s, 0, 8)];
  float hz = clampf(s->inc * SR, 20.0f, 6000.0f);
  float t60 = 0.12f * exp2f_(6.6f * s->k[1]);            // 0.12 to 12 s
  float pole = 0.82f - 0.80f * __builtin_sqrtf(s->k[2]); // damping per round
  uint32_t w0 = v->w, w = w0;
  for (int n = 0; n < 3; n++) {
    float f = hz * ratio[n];
    while (f < SR2 / (float)(STRING - 6)) f *= 2.0f; // the lowest strings play an octave higher
    float t = SR2 / f - 1.0f - pole_delay(pole, f * (6.2831853f / SR2));
    if (t < 1.0f) t = 1.0f;
    if (v->d[n] == 0.0f) v->d[n] = t;
    float d = v->d[n], dd = (t - d) * (1.0f / HALF), lp = v->lp[n];
    v->d[n] = t;
    float loss = 9.966f / (f * t60), g = loss > 12.0f ? 0.0f : 1.0f / exp2f_(loss);
    float gain = 0.10f + 0.65f * (1.0f - g), *dl = pool + n * STRING;
    w = w0;
    for (int i = 0; i < HALF; i++) {
      d += dd;
      uint32_t k = (uint32_t)d;
      float fr = d - (float)k;
      uint32_t j = w >= k ? w - k : w + STRING - k, j2 = j ? j - 1 : STRING - 1;
      float a = dl[j] + (dl[j2] - dl[j]) * fr;
      lp = a + (lp - a) * pole;
      if (++w >= STRING) w = 0;
      dl[w] = gain * x[i] + g * lp;
      y[i] += a;
    }
    v->lp[n] = lp;
  }
  v->w = w;
  // A held tone that meets a string gets loud: turn down above a peak of 0.8.
  float level = v->level, dc = v->dc;
  for (int i = 0; i < HALF; i++) {
    dc += (y[i] - dc) * 0.003f;
    float z = 1.6f * (y[i] - dc), a = absf(z);
    level = a > level ? level + (a - level) * 0.05f : level * 0.99985f;
    y[i] = softclip(level > 0.8f ? z * 0.8f / level : z);
  }
  v->level = level < 0.00001f ? 0.0f : level;
  v->dc = dc;
  up2(y, out, &v->last);
}
