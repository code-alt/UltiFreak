// SPDX-License-Identifier: MIT
// Shimmer: reverb whose tail climbs in octaves
// Time: about 0.4 to 13 s until 60 dB down (measured), held above 98 %.
// Shimmer: share of the tail that is played an octave higher in each round.
// Four delay lines in a loop. Two of them are also read at double speed with two
// cross-faded heads. What they add is taken from the normal sound, so that the energy
// in the loop stays the same: it moves up octave by octave until it fades in the highs.
#define SH_WIN 1800
#define SH_MIN 60
#define SH_MOD 20.0f
static const uint16_t sh_line[4] = {2003, 2477, 2927, 3371}, sh_diff[4] = {149, 211, 307, 431};
_Static_assert(2003 + 2477 + 2927 + 3371 + 149 + 211 + 307 + 431 <= MEM, "too long");
_Static_assert(SH_MIN + SH_WIN + SEEK + SPAN <= 2927, "looks too far back");
typedef struct {
  uint16_t w[4], d[4];
  float lp[4], low[2], hold, lfo[2], dc;
  int grain[2], off[2][2];
  Seek seek;
  int line; // where it looks
} Shimmer;

static void shimmer_render(Fx *s, const float *l, const float *r, float *ol, float *or) {
  PRIV(Shimmer, p);
  float time = knob(s, 0), sh = knob(s, 1), a, da = amount(s, &a);
  p->hold += ((s->knob[0] > 64224 ? 1.0f : 0.0f) - p->hold) * 0.01f;
  float open = 1.0f - p->hold;
  if (open < 0.001f) open = 0.0f;
  float rate = exp2s(1.32f - 5.9f * time) * (-9.96578f / SR) * open; // 60 dB = 2^9.97
  float g[4];
  for (int k = 0; k < 4; k++) g[k] = exp2s(rate * (float)sh_line[k]) * 0.5f;
  sh *= 0.43f * open;
  float keep = 1.0f - sh * sh * (0.5f + 0.15f * sh * sh); // about sqrt(1 - sh * sh)
  if (s->fresh) { // no two lines look for a match at the same time
    p->grain[0] = 1 + 150 * s->slot;
    p->grain[1] = p->grain[0] + SH_WIN / 4;
  }
  // Four times per grain a head starts again, never two at once. Look for its place before that.
  for (int j = 0; j < 2; j++) {
    int n = sh_line[j + 2];
    for (int h = 0; h < 2; h++) {
      int left = (h ? SH_WIN / 2 : SH_WIN) - p->grain[j];
      if (left < 0) left += SH_WIN;
      if ((uint32_t)(left - SEEK_LEAD) >= BLOCK) continue;
      int w = p->w[j + 2] + left;
      p->seek = (Seek){w - SH_MIN - SH_WIN / 2 - p->off[j][1 - h], w - SH_MIN - SH_WIN, 0, 0, SEEK - 1, 8, -1e9f};
      if (p->seek.a >= n) p->seek.a -= n;
      if (p->seek.b >= n) p->seek.b -= n;
      p->line = j;
    }
  }
  seek(&p->seek, s->mem + 149 + 211 + 307 + 431 + 2003 + 2477 + p->line * 2927, sh_line[p->line + 2]);
  float damp = 1.0f - 0.38f * open, in = (0.5f - 0.26f * time) * open; // long tails pile up
  // slowly changing lengths: without them single notes would ring
  p->lfo[0] = wrap(p->lfo[0] + 0.41f * BLOCK / SR);
  p->lfo[1] = wrap(p->lfo[1] + 0.29f * BLOCK / SR);
  float len[4];
  for (int k = 0; k < 4; k++) len[k] = (float)(sh_line[k] - 8) - open * SH_MOD * (1.0f + sine(p->lfo[k & 1] + (k > 1 ? 0.25f : 0.0f)));
  for (int i = 0; i < BLOCK; i++) {
    float dl = l[i], dr = r[i], x = 0.5f * (dl + dr);
    p->dc += (x - p->dc) * 0.006f;
    x = (x - p->dc) * in;
    Smp *m = s->mem;
    for (int k = 0; k < 4; k++) { // smears the attack
      int n = sh_diff[k], w = p->d[k];
      float old = GET(m[w]), v = x - 0.62f * old;
      m[w] = put(v);
      x = old + 0.62f * v;
      p->d[k] = (uint16_t)(w + 1 < n ? w + 1 : 0);
      m += n;
    }
    float y[4];
    Smp *line[4];
    for (int k = 0; k < 4; k++) {
      int n = sh_line[k], w = p->w[k];
      line[k] = m;
      y[k] = tap(m, n, w, len[k]);
      if (k > 1) {
        int j = k - 2, *off = p->off[j], g0 = p->grain[j], g1 = g0 >= SH_WIN / 2 ? g0 - SH_WIN / 2 : g0 + SH_WIN / 2;
        p->grain[j] = g0 + 1 < SH_WIN ? g0 + 1 : 0;
        int d0 = SH_MIN + SH_WIN - g0, d1 = SH_MIN + SH_WIN - g1;
        if (!g0) off[0] = p->seek.best;
        if (!g1) off[1] = p->seek.best;
        float t = (float)g0 * (2.0f / SH_WIN);
        if (t > 1.0f) t = 2.0f - t;
        t = smooth(t);
        int a0 = w - d0 - off[0], a1 = w - d1 - off[1];
        if (a0 < 0) a0 += n;
        if (a1 < 0) a1 += n;
        float up = GET(m[a0]) * t + GET(m[a1]) * (1.0f - t);
        p->low[j] += (up - p->low[j]) * 0.026f; // without lows, 200 Hz: there an octave up is
        y[k] = y[k] * keep + (up - p->low[j]) * sh; // too similar, the two would add up in each round
      }
      p->lp[k] += (y[k] - p->lp[k]) * damp;
      m += n;
    }
    const float *q = p->lp;
    float s0 = q[0] + q[1], s1 = q[0] - q[1], s2 = q[2] + q[3], s3 = q[2] - q[3];
    float f[4] = {s0 + s2, s1 + s3, s0 - s2, s1 - s3};
    for (int k = 0; k < 4; k++) {
      int w = p->w[k];
      line[k][w] = put((k & 1 ? -x : x) + g[k] * f[k]);
      p->w[k] = (uint16_t)(w + 1 < sh_line[k] ? w + 1 : 0);
    }
    float wet = clampf(2.0f * a, 0.0f, 1.0f), dry = clampf(2.0f - 2.0f * a, 0.0f, 1.0f);
    a += da;
    ol[i] = dry * dl + wet * limit(y[0] + 0.8f * y[2] - 0.35f * y[3]);
    or[i] = dry * dr + wet * limit(y[1] + 0.8f * y[3] - 0.35f * y[2]);
  }
}
