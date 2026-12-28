// SPDX-License-Identifier: MIT
// Reverse: plays the last moments backwards
// Time: length of one piece, 40 to 265 ms. Feedback: every round turns around again.
// Mono at half the sample rate. Two read heads run away from the write position and
// are cross-faded; one leans to the left, the other to the right.
typedef struct { float ph, step, d[2], last[2], lp, dc; int w; } Reverse;

static void reverse_render(Fx *s, const float *l, const float *r, float *ol, float *or) {
  PRIV(Reverse, p);
  float len = 960.0f * exp2s(2.73f * knob(s, 0)), fb = 0.85f * knob(s, 1), a, da = amount(s, &a);
  if (s->fresh) p->step = 1.0f / len;
  for (int i = 0; i < BLOCK; i += 2) {
    int w = p->w = p->w + 1 < MEM ? p->w + 1 : 0;
    float x = 0.25f * (l[i] + r[i] + l[i + 1] + r[i + 1]), y[2];
    float old = p->ph;
    p->ph = wrap(old + p->step);
    int lap = p->ph < old, mid = old < 0.5f && p->ph >= 0.5f;
    if (lap || mid) { // one head is silent: it starts again, and a new length begins
      p->d[mid] = 0.0f;
      p->step = 1.0f / len;
    }
    p->d[0] += 2.0f;
    p->d[1] += 2.0f;
    float t = 1.0f - absf(2.0f * p->ph - 1.0f);
    t = t * t * (3.0f - 2.0f * t);
    float q0 = 1.25f * t * tap(s->mem, MEM, w, p->d[0]);
    float q1 = 1.25f * (1.0f - t) * tap(s->mem, MEM, w, p->d[1]);
    p->lp += (q0 + q1 - p->lp) * 0.7f;
    p->dc += (p->lp - p->dc) * 0.02f;
    s->mem[w] = put(x + fb * limit(p->lp - p->dc));
    y[0] = q0 + 0.45f * q1;
    y[1] = q1 + 0.45f * q0;
    half_out(p->last, y, l, r, ol, or, i, a);
    a += 2.0f * da;
  }
}
