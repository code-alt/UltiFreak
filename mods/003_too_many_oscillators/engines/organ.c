// SPDX-License-Identifier: MIT
// Organ
// Drawbars: morphs through 8 settings. Perc: decaying 2 2/3' at note on. Drive.
static const uint8_t bars[8][9] = {
  // 16' 5 1/3' 8' 4' 2 2/3' 2' 1 3/5' 1 1/3' 1'
  {0, 0, 8, 0, 0, 0, 0, 0, 0},
  {8, 0, 8, 0, 0, 0, 0, 0, 0},
  {8, 3, 8, 0, 0, 0, 0, 0, 0},
  {8, 8, 8, 0, 0, 0, 0, 0, 0},
  {8, 8, 8, 6, 0, 0, 0, 0, 3},
  {8, 6, 8, 8, 4, 5, 0, 0, 0},
  {8, 0, 8, 5, 0, 7, 0, 0, 8},
  {8, 8, 8, 8, 8, 8, 8, 8, 8},
};
// drawbar steps are 3 dB each
static const float steps[9] = {0.0f, 0.0891f, 0.1259f, 0.1778f, 0.2512f, 0.3548f, 0.5012f, 0.7079f, 1.0f};
static const uint8_t mult[9] = {1, 3, 2, 4, 6, 8, 10, 12, 16}; // times half the note pitch

static void organ_render(State *s, const float *in, float *out) {
  Ramp r;
  begin(s, &r);
  float x = s->k[0] * 6.9999f;
  int a = (int)x;
  float f = x - (float)a;
  float amp[9], sum = 0.0f;
  float half = s->inc * 0.5f;
  for (int i = 0; i < 9; i++) {
    float v = steps[bars[a][i]] * (1.0f - f) + steps[bars[a + 1][i]] * f;
    sum += v * v;
    // fade out what would be above hearing
    amp[i] = v * clampf((0.2f - half * (float)mult[i]) * 20.0f, 0.0f, 1.0f);
  }
  float g = 0.55f / __builtin_sqrtf(sum);
  uint32_t step = (uint32_t)(half * 4294967296.0f);
  uint32_t ph0 = s->ph;

  for (int i = 0; i < BLOCK; i++) out[i] = 0.0f;
  float p0 = s->perc, p1 = p0 * 0.99867f; // 0.25 s
  if (p1 < 0.0001f) p1 = 0.0f;
  s->perc = p1;
  for (int n = 0; n < 9; n++) {
    float v = s->amp[n], t = amp[n] * g;
    if (n == 4) { // percussion rides on the 2 2/3' bar
      t += 0.55f * s->k[1] * p1 * clampf((0.2f - half * 6.0f) * 20.0f, 0.0f, 1.0f);
    }
    s->amp[n] = t;
    if (v == 0.0f && t == 0.0f) continue;
    float dv = (t - v) * (1.0f / BLOCK);
    // two exact sines per block, the rest by recursion: y2 = 2 cos(w) y1 - y0
    uint32_t p = ph0 * mult[n], d = step * mult[n];
    float h = sine32(d >> 1);
    float c = 2.0f - 4.0f * h * h;
    float y0 = sine32(p), y1 = sine32(p + d);
    for (int i = 0; i < BLOCK; i += 2) {
      out[i] += v * y0;
      v += dv;
      out[i + 1] += v * y1;
      v += dv;
      y0 = c * y1 - y0;
      y1 = c * y0 - y1;
    }
  }
  s->ph = ph0 + step * BLOCK;

  float dr = r.k[2];
  for (int i = 0; i < BLOCK; i++) {
    dr += r.dk[2];
    out[i] = softclip(out[i] * (1.0f + 5.0f * dr * dr)) * (1.0f - 0.3f * dr);
  }
}
