// SPDX-License-Identifier: MIT
// Blown
// A reed on an air column, as a digital waveguide at half rate. Breath: soft to
// overblown. Body: where the reed sits, thin like a sax to hollow like a
// clarinet. Air: breath noise.
#define BORE1 2048 // two delay lines, together one period
#define BORE2 (POOL - BORE1)
typedef struct { uint32_t w1, w2; float a, b, lp, env, dc, last, puff, kick, d1, d2; int seed; } Blown;

static void blown_render(State *s, const float *in, float *out) {
  Ramp r;
  begin(s, &r);
  PRIV(Blown, v);
  float *l1 = pool_of(s), *l2 = l1 + BORE1;
  float hz = clampf(s->inc * SR, 33.0f, 5000.0f);
  if (s->trig) { s->trig = 0; v->env = 0.62f; v->kick = 1.0f; v->seed = (int)(0.5f * SR2 / hz); } // start with half a wave in the bore
  float n = SR2 / hz - 2.55f, pos = 0.17f + 0.33f * s->k[1];
  float t1 = n * (1.0f - pos), t2 = n * pos;
  if (t2 < 1.0f) { t2 = 1.0f; t1 = n - 1.0f; }
  if (t1 < 1.0f) t1 = 1.0f;
  if (v->d1 == 0.0f) { v->d1 = t1; v->d2 = t2; }
  float d1 = v->d1, d2 = v->d2, e1 = (t1 - d1) * (1.0f / HALF), e2 = (t2 - d2) * (1.0f / HALF);
  v->d1 = t1; v->d2 = t2;
  float target = 0.72f + 0.23f * s->k[0], air = 0.02f + 0.5f * s->k[2] * s->k[2];
  float env = v->env, lp = v->lp, a = v->a, b = v->b, dc = v->dc, puff = v->puff, kick = v->kick, x[HALF];
  uint32_t w1 = v->w1, w2 = v->w2, rnd = s->rnd;
  int seed = v->seed;
  for (int i = 0; i < HALF; i++) {
    d1 += e1; d2 += e2;
    env += (target - env) * 0.004f; // about 5 ms
    kick *= 0.9965f; // the tongue: starts the note at once
    puff += (white(&rnd) - puff) * 0.35f;
    float p = env * (1.0f + 0.12f * kick + (air + 0.7f * kick) * puff);
    float back = -0.95f * 0.5f * (a + lp); // open end, loses some highs
    lp = a;
    float y = back - b, diff = p - y;
    float reed = clampf(0.7f + 0.3f * diff, -1.0f, 1.0f);
    w1 = (w1 + 1) & (BORE1 - 1);
    l1[w1] = p - reed * diff - back;
    if (seed > 0) { seed--; l1[w1] += 0.45f; }
    if (++w2 >= BORE2) w2 = 0;
    l2[w2] = back;
    uint32_t k = (uint32_t)d1;
    float f = d1 - (float)k, q = l1[(w1 - k) & (BORE1 - 1)];
    a = q + (l1[(w1 - k - 1) & (BORE1 - 1)] - q) * f;
    k = (uint32_t)d2;
    f = d2 - (float)k;
    uint32_t j = w2 >= k ? w2 - k : w2 + BORE2 - k, j2 = j ? j - 1 : BORE2 - 1;
    b = l2[j] + (l2[j2] - l2[j]) * f;
    dc += (y - dc) * 0.002f;
    x[i] = softclip(0.8f * (y - dc) + 0.35f * air * env * puff);
  }
  v->seed = seed; v->env = env; v->lp = lp; v->a = a; v->b = b; v->dc = dc; v->puff = puff; v->kick = kick; v->w1 = w1; v->w2 = w2;
  s->rnd = rnd;
  up2(x, out, &v->last);
}
