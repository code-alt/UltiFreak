// SPDX-License-Identifier: MIT
// Mallet
// Struck bars and glasses: five ringing modes and the knock of the stick.
// Type: which instrument. Hardness: soft to hard stick. Decay: short to long.
// The last two are natural in the middle.
#define MODES 5
typedef struct {
  float lg[MODES];  // log2 of the frequency ratio
  float amp[MODES], t60[MODES];
  float knock, trem; // stick noise, vibraphone motor
} Bar;
static const Bar mallet_bars[6] = {
  {{0.0f, 1.996f, 3.31f, 4.12f, 4.75f}, {1.0f, 0.30f, 0.12f, 0.05f, 0.02f}, {1.3f, 0.40f, 0.12f, 0.06f, 0.04f}, 0.50f, 0.0f},    // Marimba
  {{0.0f, 1.998f, 3.32f, 4.20f, 4.90f}, {1.0f, 0.22f, 0.10f, 0.04f, 0.02f}, {5.0f, 2.00f, 0.60f, 0.30f, 0.15f}, 0.20f, 0.30f},   // Vibes
  {{0.0f, 2.53f, 3.72f, 1.0f, 4.60f}, {1.0f, 0.28f, 0.10f, 0.06f, 0.04f}, {1.8f, 0.30f, 0.12f, 0.80f, 0.05f}, 0.70f, 0.0f},      // Kalimba
  {{0.0f, 1.001f, 1.590f, 2.006f, 2.33f}, {1.0f, 0.75f, 0.35f, 0.30f, 0.16f}, {1.6f, 1.30f, 0.80f, 0.55f, 0.35f}, 0.35f, 0.0f},  // Steel
  {{0.0f, 1.214f, 2.087f, 2.729f, 3.23f}, {1.0f, 0.42f, 0.30f, 0.20f, 0.12f}, {4.0f, 2.20f, 1.30f, 0.80f, 0.45f}, 0.15f, 0.0f},  // Glass
  {{0.0f, 1.0f, 1.585f, 2.057f, 2.441f}, {0.35f, 0.90f, 0.75f, 0.50f, 0.35f}, {6.0f, 5.00f, 3.60f, 2.40f, 1.50f}, 0.30f, 0.0f},  // Chimes
};
typedef struct { float x[MODES], y[MODES], knock, z[2], lfo; } Mallet;

static void mallet_render(State *s, const float *in, float *out) {
  Ramp r;
  begin(s, &r);
  PRIV(Mallet, v);
  const Bar *b = &mallet_bars[pick(s, 0, 6)];
  float hz = s->inc * SR, hard = 2.0f * s->k[1] - 1.0f;
  if (s->trig) {
    s->trig = 0;
    float a[MODES], sum = 0.0f, tilt = hard * (hard > 0.0f ? 0.8f : 1.4f);
    for (int n = 0; n < MODES; n++) {
      a[n] = b->amp[n] * exp2s(b->lg[n] * tilt);
      sum += a[n] * a[n];
    }
    sum = 0.72f / __builtin_sqrtf(sum);
    for (int n = 0; n < MODES; n++) v->x[n] = a[n] * sum; // y goes on: no click
    v->knock = b->knock * exp2s(1.6f * hard);
  }
  // low bars ring longer
  float len = exp2s(5.0f * s->k[2] - 2.5f) * clampf(__builtin_sqrtf(220.0f / (hz + 20.0f)), 0.35f, 1.8f);
  float mix[BLOCK];
  for (int i = 0; i < BLOCK; i++) mix[i] = 0.0f;
  for (int n = 0; n < MODES; n++) {
    float f = hz * exp2f_(b->lg[n]), x = v->x[n], y = v->y[n];
    if (f > 21000.0f || absf(x) + absf(y) < 0.00002f) { v->x[n] = v->y[n] = 0.0f; continue; }
    uint32_t w = (uint32_t)(f * (4294967296.0f / SR));
    float g = 1.0f - 6.9f / (b->t60[n] * len * SR);
    float c = g * sine32(w + 0x40000000u), q = g * sine32(w);
    for (int i = 0; i < BLOCK; i++) {
      float t = c * x - q * y;
      y = q * x + c * y;
      x = t;
      mix[i] += y;
    }
    v->x[n] = x; v->y[n] = y;
  }
  if (v->knock > 0.0001f) {
    float e = v->knock, de = decay(&v->knock, hard > 0.0f ? 0.003f : 0.005f);
    float g = clampf((900.0f + 1.5f * hz) * exp2s(1.5f * hard) * (3.14159f / SR), 0.01f, 0.7f);
    uint32_t rnd = s->rnd;
    for (int i = 0; i < BLOCK; i++) { e += de; mix[i] += e * band(v->z, white(&rnd), g, 1.1f); }
    s->rnd = rnd;
  } else v->knock = 0.0f;
  v->lfo += 5.2f * BLOCK / SR;
  if (v->lfo >= 1.0f) v->lfo -= 1.0f;
  float a0 = s->pw, a1 = 1.0f - b->trem * (0.5f + 0.5f * sinpi(2.0f * v->lfo - 1.0f));
  if (a0 == 0.0f) a0 = a1;
  s->pw = a1;
  float da = (a1 - a0) * (1.0f / BLOCK);
  for (int i = 0; i < BLOCK; i++) { a0 += da; out[i] = softclip(a0 * mix[i]); }
}
