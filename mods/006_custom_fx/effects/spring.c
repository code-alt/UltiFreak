// SPDX-License-Identifier: MIT
// Spring: a spring reverb tank with two springs
// Decay: 0.6 to 4.5 s until 60 dB down (measured). Boing: how far the highs lag behind, the chirp of a kicked spring.
// Half the sample rate. Each spring is a loop of a delay and a chain of all-pass
// filters (first order, stretched to three samples), which delay highs more than lows.
#define SP_N 22
#define SP_LEN 1000
typedef float __attribute__((may_alias)) Word;
typedef struct { float in, lp[2], dc[2], last[2]; int w, z; } Spring;
static const uint16_t sp_len[2] = {811, 983}; // 34 and 41 ms

static void spring_render(Fx *s, const float *l, const float *r, float *ol, float *or) {
  PRIV(Spring, p);
  float t60 = 0.45f * exp2s(3.95f * knob(s, 0)), k = 0.3f + 0.42f * knob(s, 1), a, da = amount(s, &a);
  float g[2];
  for (int n = 0; n < 2; n++) g[n] = (n ? -1.0f : 1.0f) * exp2s(-9.96578f * ((float)sp_len[n] + 60.0f) / (t60 * 0.5f * SR));
  for (int i = 0; i < BLOCK; i += 2) {
    float x = 0.25f * (l[i] + r[i] + l[i + 1] + r[i + 1]), y[2];
    p->in += (x - p->in) * 0.6f;
    int w = p->w = p->w + 1 < SP_LEN ? p->w + 1 : 0;
    p->z = p->z < 2 ? p->z + 1 : 0;
    for (int n = 0; n < 2; n++) {
      Smp *line = s->mem + n * SP_LEN;
      int j = w - sp_len[n];
      float v = p->in + g[n] * GET(line[j < 0 ? j + SP_LEN : j]);
      Word *z = (Word *)(s->mem + 2 * SP_LEN) + n * SP_N * 3 + p->z * SP_N;
      for (int c = 0; c < SP_N; c++) { // (k + z^-3) / (1 + k z^-3)
        float old = z[c], q = v - k * old;
        z[c] = q;
        v = k * q + old;
      }
      p->lp[n] += (v - p->lp[n]) * 0.62f; // springs end near 4 kHz
      p->dc[n] += (p->lp[n] - p->dc[n]) * 0.01f;
      y[n] = p->lp[n] - p->dc[n];
      line[w] = put(y[n]);
    }
    float m[2] = {limit(0.8f * y[0] + 0.35f * y[1]), limit(0.8f * y[1] + 0.35f * y[0])};
    half_out(p->last, m, l, r, ol, or, i, a);
    a += 2.0f * da;
  }
}
