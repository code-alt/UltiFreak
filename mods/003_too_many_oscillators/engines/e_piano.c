// SPDX-License-Identifier: MIT
// E-Piano
// Two FM pairs. Tine: bell partial at the attack. Decay: 0.3 s to endless,
// shorter for high notes. Bark: how hard the tone growls at the attack.

static void epiano_render(State *s, const float *in, float *out) {
  Ramp r;
  begin(s, &r);
  if (s->trig) { s->trig = 0; s->e1 = s->e2 = s->e3 = 1.0f; }
  float f = s->inc * SR;
  float key = clampf(__builtin_sqrtf(261.6f / f), 0.3f, 2.0f);
  float tau = 0.3f * exp2f_(5.0f * s->k[1]) * key; // seconds
  const float dt = BLOCK / SR;
  if (s->k[1] < 0.985f) s->e1 -= s->e1 * (dt / tau);
  s->e2 -= s->e2 * (dt / (0.45f * key));
  s->e3 -= s->e3 * (dt / (0.16f * key));
  if (s->e1 < 0.00001f) s->e1 = 0.0f;
  if (s->e2 < 0.00001f) s->e2 = 0.0f;
  if (s->e3 < 0.00001f) s->e3 = 0.0f;

  // less modulation where the side bands would pass hearing
  float hi = clampf((0.21f - s->inc * 4.0f) * 10.0f, 0.0f, 1.0f);
  float bell = clampf((0.21f - s->inc * 16.0f) * 10.0f, 0.0f, 1.0f);
  float a1 = 0.72f * s->e1;
  float m1 = (0.25f + s->k[2] * (0.5f + 1.9f * s->e2)) * (0.35f + 0.65f * s->e1) * hi * TURN;
  float m2 = 1.3f * s->k[0] * s->e3 * bell * TURN;
  float a = s->g1, b = s->g2, c = s->g3;
  float da = (a1 - a) * (1.0f / BLOCK), db = (m1 - b) * (1.0f / BLOCK), dc = (m2 - c) * (1.0f / BLOCK);
  s->g1 = a1; s->g2 = m1; s->g3 = m2;
  uint32_t p = s->ph;
  float inc = r.inc;
  for (int i = 0; i < BLOCK; i++) {
    inc += r.dinc;
    p += (uint32_t)(inc * 4294967296.0f);
    a += da; b += db; c += dc;
    float y0 = sine32(p);
    float y = sine32(p + (uint32_t)(int32_t)(b * y0));
    float z = m2 != 0.0f ? sine32(p + (uint32_t)(int32_t)(c * sine32(p * 14u))) : y0;
    out[i] = a * (0.62f * y + 0.38f * z);
  }
  s->ph = p;
}
