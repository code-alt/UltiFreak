// SPDX-License-Identifier: MIT
// Reverse: plays the last moments backwards
// Time: length of one piece, 0.04 to 0.74 s. Feedback: every round turns around again.
// Mono at half the sample rate. Each new sample takes the place of the one just played,
// and at the end of a piece the direction turns: so a piece needs only its own length of
// memory, not twice as much. The pieces are cross-faded. What the old one still plays
// during that has been overwritten by then, so the start of each piece is kept.
// One piece leans to the left, the next to the right.
#define RV_FADE 1536
#define RV_RING (MEM + FAR_MEM - 2 * RV_FADE)
typedef struct { int len, k, pos, dir, valid, whole, in, fade, tail, odd; float last[2], lp, dc; } Reverse;

static void reverse_render(Fx *s, const float *l, const float *r, float *ol, float *or) {
  PRIV(Reverse, p);
  int want = (int)(960.0f * exp2s(4.21f * knob(s, 0)));
  float fb = 0.85f * knob(s, 1), a, da = amount(s, &a);
  if (s->fresh) p->dir = 1;
  for (int i = 0; i < BLOCK; i += 2) {
    if (p->k >= p->len) { // turn around
      p->tail = p->whole;
      p->in = p->whole ? p->fade : 240;
      if (p->in > want) p->in = want;
      p->valid = p->len;
      p->whole = want == p->len; // or else the memory does not go on behind the end of the piece
      p->len = want;
      p->fade = want / 3 < RV_FADE ? want / 3 : RV_FADE;
      p->k = 0;
      p->dir = -p->dir;
      p->odd ^= 1;
    } else {
      p->pos += p->dir;
      if (p->pos < 0) p->pos = RV_RING - 1;
      if (p->pos >= RV_RING) p->pos = 0;
    }
    int k = p->k++;
    float x = 0.25f * (l[i] + r[i] + l[i + 1] + r[i + 1]), y[2], q0 = 0.0f, q1 = 0.0f, t = 1.0f;
    Smp *m = p->pos < MEM ? s->mem + p->pos : FAR(s->slot) + (p->pos - MEM), *kept = FAR(s->slot) + (FAR_MEM - RV_FADE * (1 + p->odd)) + k;
    int end = p->len < p->valid ? p->len : p->valid;
    if (k < end) q0 = GET(*m) * (p->whole ? 1.0f : clampf((float)(end - k) * (1.0f / 240.0f), 0.0f, 1.0f));
    if (k < p->in) {
      t = smooth((float)k / (float)p->in);
      if (p->tail) q1 = 1.25f * (1.0f - t) * GET(*kept);
    }
    if (k < p->fade) *kept = put(q0);
    q0 *= 1.25f * t;
    p->lp += (q0 + q1 - p->lp) * 0.7f;
    p->dc += (p->lp - p->dc) * 0.02f;
    *m = put(x + fb * limit(p->lp - p->dc));
    y[p->odd] = q0 + 0.45f * q1;
    y[!p->odd] = q1 + 0.45f * q0;
    half_out(p->last, y, l, r, ol, or, i, a);
    a += 2.0f * da;
  }
}
