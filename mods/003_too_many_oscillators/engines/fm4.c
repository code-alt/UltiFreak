// SPDX-License-Identifier: MIT
// 4-Op FM
// Two carriers, each with one modulator; the first modulator feeds back.
// Patch: six sounds. Amount: modulation depth. Decay: 0.1x to endless.
typedef struct {
  float c1, m1, i1, t1; // carrier ratio, modulator ratio, depth (radians), modulator decay (s)
  float c2, m2, i2, t2;
  float mix, fb, hold, body; // level of pair 2, feedback, depth that stays, carrier decay (s)
} Patch;
static const Patch patches[6] = {
  {1.0f, 3.5f, 2.6f, 1.20f, 2.0f, 7.0f, 1.4f, 0.50f, 0.45f, 0.0f, 0.15f, 2.2f},   // Bell
  {1.0f, 1.0f, 2.8f, 0.25f, 0.5f, 1.0f, 1.6f, 0.15f, 0.55f, 0.5f, 0.25f, 1.6f},   // Bass
  {1.0f, 1.0f, 2.4f, -0.12f, 1.003f, 1.0f, 1.8f, -0.20f, 0.8f, 0.6f, 0.6f, 0.0f}, // Brass
  {1.0f, 3.0f, 2.6f, 0.12f, 1.0f, 5.0f, 1.5f, 0.06f, 0.5f, 0.7f, 0.2f, 0.9f},     // Clav
  {1.0f, 2.0f, 1.2f, 0.60f, 3.0f, 14.0f, 1.0f, 0.12f, 0.35f, 0.0f, 0.3f, 1.4f},   // Glass
  {1.0f, 0.5f, 2.2f, 2.00f, 2.01f, 0.5f, 1.4f, 3.00f, 0.6f, 0.9f, 0.5f, 0.0f},    // Growl
};

static void fm_render(State *s, const float *in, float *out) {
  Ramp r;
  begin(s, &r);
  const Patch *q = &patches[(int)(s->k[0] * 5.9999f)];
  if (s->trig) { s->trig = 0; s->e1 = 1.0f; s->e2 = q->t1 < 0.0f ? 0.0f : 1.0f; s->e3 = q->t2 < 0.0f ? 0.0f : 1.0f; }
  const float dt = BLOCK / SR;
  float len = 0.1f * exp2f_(5.6f * s->k[2]); // 0.1 to 5 times the patch's own times
  int keep = s->k[2] > 0.985f;
  if (q->body > 0.0f && !keep) s->e1 -= s->e1 * (dt / (q->body * len));
  // negative time: the depth rises instead of falling
  if (q->t1 < 0.0f) s->e2 += (1.0f - s->e2) * (-dt / q->t1);
  else if (!keep) s->e2 -= s->e2 * (dt / (q->t1 * len));
  if (q->t2 < 0.0f) s->e3 += (1.0f - s->e3) * (-dt / q->t2);
  else if (!keep) s->e3 -= s->e3 * (dt / (q->t2 * len));
  if (s->e1 < 0.00001f) s->e1 = 0.0f;
  if (s->e2 < 0.00001f) s->e2 = 0.0f;
  if (s->e3 < 0.00001f) s->e3 = 0.0f;

  float amt = s->k[1] * 1.2f, stay = q->hold;
  float d1 = amt * q->i1 * (stay + (1.0f - stay) * s->e2) * clampf((0.21f - s->inc * (q->c1 + 2.0f * q->m1)) * 10.0f, 0.0f, 1.0f);
  float d2 = amt * q->i2 * (stay + (1.0f - stay) * s->e3) * clampf((0.21f - s->inc * (q->c2 + 2.0f * q->m2)) * 10.0f, 0.0f, 1.0f);
  float a1 = 0.8f / (1.0f + q->mix) * s->e1;
  float a = s->g1, b = s->g2, c = s->g3;
  float da = (a1 - a) * (1.0f / BLOCK), db = (d1 - b) * (1.0f / BLOCK), dc = (d2 - c) * (1.0f / BLOCK);
  s->g1 = a1; s->g2 = d1; s->g3 = d2;
  float w = s->inc * 4294967296.0f;
  uint32_t ic1 = (uint32_t)(w * q->c1), im1 = (uint32_t)(w * q->m1);
  uint32_t ic2 = (uint32_t)(w * q->c2), im2 = (uint32_t)(clampf(s->inc * q->m2, 0.0f, 0.45f) * 4294967296.0f);
  uint32_t *p = s->op;
  float fb = s->low, fk = q->fb * clampf(amt, 0.0f, 1.0f);
  for (int i = 0; i < BLOCK; i++) {
    a += da; b += db; c += dc;
    p[0] += ic1; p[1] += im1; p[2] += ic2; p[3] += im2;
    float m = sine32(p[1] + radians(fk * fb));
    fb = 0.5f * (fb + m);
    float y = sine32(p[0] + radians(b * m));
    float z = sine32(p[2] + radians(c * sine32(p[3])));
    out[i] = a * (y + q->mix * z);
  }
  s->low = fb;
}
