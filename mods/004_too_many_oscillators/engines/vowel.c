// SPDX-License-Identifier: MIT
#include "voice.h"
// Vowel
// Osc 1 through the choir's formants. Vowel: U O A E I. Focus: sharpness.
// Size: from a large to a small throat, natural in the middle.
static void vowel_render(State *s, const float *in, float *out) {
  Ramp r;
  begin(s, &r);
  float a1[4], a2[4], a3[4], g[4];
  formants(s->k[0], 0.0f, 1.9f - 1.55f * s->k[1], 0.57435f * exp2f_(1.6f * s->k[2]), a1, a2, a3, g);
  float *z = s->flt, make = 3.2f + 1.6f * s->k[1];
  for (int i = 0; i < BLOCK; i++) out[i] = softclip(make * voice_filter(z, in[i], a1, a2, a3, g));
}
