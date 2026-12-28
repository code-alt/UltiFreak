// SPDX-License-Identifier: MIT
// Tremolo and auto-pan
// Rate: 0.1 to 25.6 Hz. Width: both sides together, then apart, up to full panning.
// Amount is the depth.
typedef struct { float ph, g[2]; } Tremolo;

static void tremolo_render(Fx *s, const float *l, const float *r, float *ol, float *or) {
  PRIV(Tremolo, p);
  float hz = 0.1f * exp2s(8.0f * knob(s, 0)), width = knob(s, 1), depth = 0.5f * knob(s, 2);
  p->ph = wrap(p->ph + hz * (BLOCK / SR));
  float n0 = 1.0f - depth * (1.0f - sine(p->ph + 0.25f)), n1 = 1.0f - depth * (1.0f - sine(p->ph + 0.25f + 0.5f * width));
  if (s->fresh) { p->g[0] = n0; p->g[1] = n1; }
  float g0 = p->g[0], g1 = p->g[1], d0 = (n0 - g0) * (1.0f / BLOCK), d1 = (n1 - g1) * (1.0f / BLOCK);
  p->g[0] = n0; p->g[1] = n1;
  for (int i = 0; i < BLOCK; i++) {
    float x = l[i], y = r[i];
    g0 += d0; g1 += d1;
    ol[i] = x * g0;
    or[i] = y * g1;
  }
}
