// SPDX-License-Identifier: MIT
// Rotary: speaker cabinet with a turning horn and drum
// Speed: 0.7 to 7 turns per second; like the real thing it takes a moment to
// follow, the drum longer than the horn. Drive: tube-like saturation.
#define RO_LEN 256
typedef struct { float hz[2], ph[2], lp[2], d[2], g[4]; int w; } Rotary;

static void rotary_render(Fx *s, const float *l, const float *r, float *ol, float *or) {
  PRIV(Rotary, p);
  float drive = knob(s, 1), a, da = amount(s, &a);
  float target = 0.7f * exp2s(3.33f * knob(s, 0));
  if (s->fresh) { p->hz[0] = target; p->hz[1] = 0.85f * target; }
  p->hz[0] += (target - p->hz[0]) * 0.0006f;          // 0.55 s
  p->hz[1] += (0.85f * target - p->hz[1]) * 0.00015f; // 2.2 s
  for (int k = 0; k < 2; k++) p->ph[k] = wrap(p->ph[k] + p->hz[k] * (BLOCK / SR));
  // two microphones a quarter turn apart
  float h0 = sine(p->ph[0]), h1 = sine(p->ph[0] + 0.25f), b0 = sine(p->ph[1]), b1 = sine(p->ph[1] + 0.25f);
  float dn[2] = {40.0f + 17.0f * h0, 40.0f + 17.0f * h1};
  float gn[4] = {0.8f + 0.34f * h1, 0.8f - 0.34f * h0, 0.9f + 0.24f * b1, 0.9f - 0.24f * b0};
  float dd[2], dg[4];
  for (int k = 0; k < 2; k++) {
    if (s->fresh) p->d[k] = dn[k];
    dd[k] = (dn[k] - p->d[k]) * (1.0f / BLOCK);
  }
  for (int k = 0; k < 4; k++) {
    if (s->fresh) p->g[k] = gn[k];
    dg[k] = (gn[k] - p->g[k]) * (1.0f / BLOCK);
  }
  float pre = 1.0f + 23.0f * drive * drive, post = 1.0f / ((1.0f + (pre - 1.0f) * 0.42f) * LOUD);
  pre *= LOUD;
  for (int i = 0; i < BLOCK; i++) {
    float dl = l[i], dr = r[i], x = softclip(0.5f * (dl + dr) * pre) * post;
    p->lp[0] += (x - p->lp[0]) * 0.1f; // 800 Hz
    p->lp[1] += (p->lp[0] - p->lp[1]) * 0.1f;
    float lo = p->lp[1];
    int w = p->w = (p->w + 1) & (RO_LEN - 1);
    s->mem[w] = put(x - lo);
    for (int k = 0; k < 2; k++) p->d[k] += dd[k];
    for (int k = 0; k < 4; k++) p->g[k] += dg[k];
    float y0 = tap(s->mem, RO_LEN, w, p->d[0]) * p->g[0] + lo * p->g[2];
    float y1 = tap(s->mem, RO_LEN, w, p->d[1]) * p->g[1] + lo * p->g[3];
    ol[i] = dl + (0.75f * y0 - dl) * a;
    or[i] = dr + (0.75f * y1 - dr) * a;
    a += da;
  }
}
