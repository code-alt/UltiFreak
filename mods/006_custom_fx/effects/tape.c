// SPDX-License-Identifier: MIT
// Tape: an old tape machine
// Wobble: slow and fast pitch drift. Drive: saturation and dull highs.
#define TA_LEN 1024
typedef struct { float wow, flut, drift, aim, d, lp[2][2]; int w; uint32_t rnd; } Tape;

static void tape_render(Fx *s, const float *l, const float *r, float *ol, float *or) {
  PRIV(Tape, p);
  float wob = knob(s, 0), drive = knob(s, 1), a, da = amount(s, &a);
  p->wow = wrap(p->wow + 0.55f * BLOCK / SR);
  p->flut = wrap(p->flut + 6.3f * BLOCK / SR);
  float n = white(&p->rnd);
  if ((p->rnd >> 16 & 511) == 0) p->aim = 2.0f * n - (float)(int)(2.0f * n);
  p->drift += (p->aim - p->drift) * 0.0012f;
  float d = 8.0f + wob * wob * (300.0f + 190.0f * sine(p->wow) + 90.0f * p->drift + 9.0f * sine(p->flut));
  if (s->fresh) p->d = d;
  float dd = clampf((d - p->d) * (1.0f / BLOCK), -0.2f, 0.2f);
  float pre = 1.5f + 22.0f * drive * drive, post = 1.0f / ((1.5f + (pre - 1.5f) * 0.42f) * LOUD), c = 0.86f - 0.5f * drive;
  pre *= LOUD;
  for (int i = 0; i < BLOCK; i++) {
    float in[2] = {l[i], r[i]}, y[2];
    int w = p->w = (p->w + 1) & (TA_LEN - 1);
    p->d += dd;
    for (int k = 0; k < 2; k++) {
      Smp *m = s->mem + k * TA_LEN;
      m[w] = put(in[k]);
      float x = softclip(tap(m, TA_LEN, w, p->d) * pre) * post, *q = p->lp[k];
      q[0] += (x - q[0]) * c;
      q[1] += (q[0] - q[1]) * c;
      y[k] = 0.75f * q[1];
    }
    ol[i] = in[0] + (y[0] - in[0]) * a;
    or[i] = in[1] + (y[1] - in[1]) * a;
    a += da;
  }
}
