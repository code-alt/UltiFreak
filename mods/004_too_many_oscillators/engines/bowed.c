// SPDX-License-Identifier: MIT
// Bowed
// A bowed string as a digital waveguide at half rate. Bow: pressure. Position:
// near the bridge (glassy) to over the fingerboard (round). Body: size of the
// wooden body, a violin in the middle, a cello to the right.
#define NECK 2048
#define BRIDGE (POOL - NECK)
static const float body_hz[3] = {290.0f, 540.0f, 2600.0f};
static const float body_k[3] = {0.20f, 0.22f, 0.45f};
static const float body_g[3] = {0.20f, 0.20f, 0.55f};
typedef struct { uint32_t w1, w2; float a, b, lp, env, last, dc, d1, d2, z[6]; } Bowed;

static void bowed_render(State *s, const float *in, float *out) {
  Ramp r;
  begin(s, &r);
  PRIV(Bowed, v);
  float *l1 = pool_of(s), *l2 = l1 + NECK;
  float hz = clampf(s->inc * SR, 27.5f, 5000.0f), w = hz * (6.2831853f / SR2);
  if (s->trig) { s->trig = 0; v->env *= 0.3f; }
  float pole = 0.62f, n = SR2 / hz - 1.7f - pole_delay(pole, w), pos = 0.06f + 0.30f * s->k[1];
  float t1 = n * (1.0f - pos), t2 = n * pos;
  if (t2 < 3.0f) { t2 = 3.0f; t1 = n - 3.0f; } // high notes: not too near the bridge
  if (t1 < 1.0f) t1 = 1.0f;
  if (v->d1 == 0.0f) { v->d1 = t1; v->d2 = t2; }
  float d1 = v->d1, d2 = v->d2, e1 = (t1 - d1) * (1.0f / HALF), e2 = (t2 - d2) * (1.0f / HALF);
  v->d1 = t1; v->d2 = t2;
  float slope = 5.0f - 3.6f * s->k[0], target = 0.16f + 0.10f * s->k[0];
  float size = exp2s(1.2f - 2.4f * s->k[2]), g[3], loud = 2.9f - 1.3f * s->k[0];
  for (int m = 0; m < 3; m++) g[m] = body_hz[m] * size * (3.14159f / SR2);
  float a = v->a, b = v->b, lp = v->lp, env = v->env, dc = v->dc, x[HALF];
  uint32_t w1 = v->w1, w2 = v->w2, rnd = s->rnd;
  for (int i = 0; i < HALF; i++) {
    d1 += e1; d2 += e2;
    env += (target - env) * 0.0009f; // about 25 ms
    lp = b * (1.0f - pole) + lp * pole;
    float bridge = -0.95f * lp, nut = -a;
    float diff = env * (1.0f + 0.03f * white(&rnd)) - (bridge + nut);
    float t = absf(diff * slope) + 0.75f; // how much the hair sticks
    t *= t;
    t = 1.0f / (t * t);
    diff *= clampf(t, 0.01f, 0.98f);
    w1 = (w1 + 1) & (NECK - 1);
    l1[w1] = bridge + diff;
    if (++w2 >= BRIDGE) w2 = 0;
    l2[w2] = nut + diff;
    uint32_t k = (uint32_t)d1;
    float f = d1 - (float)k, q = l1[(w1 - k) & (NECK - 1)];
    a = q + (l1[(w1 - k - 1) & (NECK - 1)] - q) * f;
    k = (uint32_t)d2;
    f = d2 - (float)k;
    uint32_t j = w2 >= k ? w2 - k : w2 + BRIDGE - k, j2 = j ? j - 1 : BRIDGE - 1;
    b = l2[j] + (l2[j2] - l2[j]) * f;
    dc += (b - dc) * 0.002f;
    float y = b - dc, sum = 0.55f * y;
    for (int m = 0; m < 3; m++) sum += body_g[m] * band(v->z + 2 * m, y, g[m], body_k[m]);
    x[i] = softclip(loud * sum);
  }
  v->a = a; v->b = b; v->lp = lp; v->env = env; v->dc = dc; v->w1 = w1; v->w2 = w2;
  s->rnd = rnd;
  up2(x, out, &v->last);
}
