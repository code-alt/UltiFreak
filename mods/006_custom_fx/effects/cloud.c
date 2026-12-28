// SPDX-License-Identifier: MIT
// Cloud: the last half second as a swarm of grains
// Size: length of a grain, 25 to 260 ms. Scatter: first the grains spread out in time,
// above 40 % more and more of them play an octave higher or lower.
// Mono memory at half the sample rate; every grain has its own place in the stereo image.
#define CL_N 5
typedef struct { float d, dd, ph, step, pan[2]; } Grain;
typedef struct { Grain g[CL_N]; float wait, last[2]; int w, next, full; uint32_t rnd; } Cloud;

static void cloud_render(Fx *s, const float *l, const float *r, float *ol, float *or) {
  PRIV(Cloud, p);
  float len = 600.0f * exp2s(3.38f * knob(s, 0)), sc = knob(s, 1), a, da = amount(s, &a);
  float level = 0.62f + 0.4f * clampf(4.0f * sc, 0.0f, 1.0f); // spread out, the grains no longer add up
  if (s->fresh) p->rnd = 0x2545f491u + s->slot * 77777u;
  for (int i = 0; i < BLOCK; i += 2) {
    int w = p->w = p->w + 1 < MEM ? p->w + 1 : 0;
    if (p->full < MEM) p->full++;
    s->mem[w] = put(0.25f * (l[i] + r[i] + l[i + 1] + r[i + 1]));
    p->wait -= 1.0f;
    if (p->wait <= 0.0f) {
      int k = 0; // a free grain
      while (k < CL_N && p->g[k].step > 0.0f) k++;
      if (k < CL_N) {
        Grain *g = &p->g[k];
        float u = absf(white(&p->rnd)), turn = 0.8f * white(&p->rnd), rate = 1.0f;
        if (absf(white(&p->rnd)) < 1.5f * (sc - 0.4f)) rate = white(&p->rnd) > -0.3f ? 2.0f : 0.5f;
        float lo = rate > 1.0f ? len + 4.0f : 4.0f, hi = (float)(MEM - 8) - (rate < 1.0f ? 0.5f * len : 0.0f);
        g->d = lo + (hi - lo) * sc * u;
        g->dd = 1.0f - rate;
        g->ph = 0.0f;
        g->step = g->d + 0.5f * len < (float)p->full ? 1.0f / len : 0.0f; // 0: not recorded yet
        g->pan[0] = turn > 0.0f ? 1.0f - turn : 1.0f;
        g->pan[1] = turn < 0.0f ? 1.0f + turn : 1.0f;
      }
      p->wait += len * 0.27f * (1.0f + 0.2f * white(&p->rnd));
    }
    float y[2] = {0.0f, 0.0f};
    for (int k = 0; k < CL_N; k++) {
      Grain *g = &p->g[k];
      if (g->step <= 0.0f) continue;
      g->ph += g->step;
      if (g->ph >= 1.0f) { g->step = 0.0f; continue; }
      float t = 1.0f - absf(2.0f * g->ph - 1.0f), v = level * smooth(t) * tap(s->mem, MEM, w, g->d);
      g->d += g->dd;
      y[0] += v * g->pan[0];
      y[1] += v * g->pan[1];
    }
    half_out(p->last, y, l, r, ol, or, i, a);
    a += 2.0f * da;
  }
}
