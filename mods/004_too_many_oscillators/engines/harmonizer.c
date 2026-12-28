// SPDX-License-Identifier: MIT
// Harmonizer
// Two more voices that play osc 1's sound at other pitches. Voice 1, Voice 2: -12 to
// +12 semitones. Balance: from the first to the second. Each voice has two read heads
// that cross-fade over a window that is a multiple of the note's period, so tones stay
// clean.
#define HZ_LEN POOL
static inline float hz_read(const float *dl, uint32_t w, float t) {
  uint32_t k = (uint32_t)t, j = w >= k ? w - k : w + HZ_LEN - k, j2 = j ? j - 1 : HZ_LEN - 1;
  return dl[j] + (dl[j2] - dl[j]) * (t - (float)k);
}
typedef struct { uint32_t w; float pos[2], win, last, g[2], semi[2]; } Harmonizer;

static void harmonizer_render(State *s, const float *in, float *out) {
  Ramp r;
  begin(s, &r);
  PRIV(Harmonizer, v);
  float *dl = pool_of(s), x[HALF], y[HALF];
  down2(in, x);
  float period = SR2 / clampf(s->inc * SR, 25.0f, 5000.0f), win = 2.0f * period;
  if (win > (float)(HZ_LEN - 4)) win = period; // below 34 Hz
  else while (win < 800.0f) win += 2.0f * period;
  if (v->win == 0.0f || absf(win - v->win) > 0.02f * win) v->win = win; // a new note
  win = v->win += (win - v->win) * 0.2f;
  float half = 0.5f * win, iw = 2.0f / win, b = s->k[2];
  float to[2] = {b < 0.5f ? 0.8f : 1.6f * (1.0f - b), b > 0.5f ? 0.8f : 1.6f * b};
  uint32_t w0 = v->w, w = w0;
  for (int i = 0; i < HALF; i++) {
    if (++w >= HZ_LEN) w = 0;
    dl[w] = x[i];
    y[i] = 0.0f;
  }
  for (int n = 0; n < 2; n++) {
    float semi = (float)(int)pick(s, n, 25) - 12.0f, g = v->g[n], t = v->pos[n];
    if (semi != v->semi[n]) { // fade out, then take the new pitch
      to[n] = 0.0f;
      if (g < 0.01f) v->semi[n] = semi;
    }
    float dg = (to[n] - g) * (0.25f / HALF), step = 1.0f - exp2s(v->semi[n] * (1.0f / 12.0f));
    w = w0;
    for (int i = 0; i < HALF; i++) {
      if (++w >= HZ_LEN) w = 0;
      t += step;
      if (t >= win) t -= win;
      if (t < 0.0f) t += win;
      if (t >= win) t = 0.0f; // the window became shorter
      float t2 = t >= half ? t - half : t + half, f = 1.0f - absf(t - half) * iw; // 0 at the ends
      float p = hz_read(dl, w, t), q = hz_read(dl, w, t2);
      g += dg;
      y[i] += g * (q + (p - q) * f);
    }
    v->g[n] = g;
    v->pos[n] = t;
  }
  v->w = w;
  up2(y, out, &v->last);
}
