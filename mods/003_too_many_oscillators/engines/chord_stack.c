// SPDX-License-Identifier: MIT
// Chord Stack
// Four voices from one key. Chord: which one. Voicing: how it is spread.
// Shape: saw to square.
static const uint8_t stack_notes[12][4] = {
  {0, 12, 0, 12}, {0, 7, 12, 19}, {0, 2, 7, 12}, {0, 5, 7, 12}, {0, 3, 7, 12}, {0, 4, 7, 12},
  {0, 3, 7, 10},  {0, 4, 7, 10},  {0, 4, 7, 11}, {0, 3, 10, 14}, {0, 4, 11, 14}, {0, 3, 6, 9},
};
static const int8_t stack_moves[6][4] = { // semitones per note
  {0, 0, 0, 0}, {12, 0, 0, 0}, {12, 12, 0, 0}, {0, 12, 0, 12}, {-12, 0, 12, 0}, {-12, 0, 0, 0},
};
static const float stack_tune[4] = {1.0f, 1.0011f, 0.9992f, 1.0015f}; // about 2 cents: some life
typedef struct { float p[4], init; } Stack;

static void chord_render(State *s, const float *in, float *out) {
  Ramp r;
  begin(s, &r);
  PRIV(Stack, v);
  if (v->init == 0.0f) {
    v->init = 1.0f;
    for (int n = 1; n < 4; n++) v->p[n] = 0.27f * (float)n;
  }
  const uint8_t *c = stack_notes[pick(s, 0, 12)];
  const int8_t *m = stack_moves[pick(s, 1, 6)];
  float x[BLOCK];
  for (int i = 0; i < BLOCK; i++) x[i] = 0.0f;
  for (int n = 0; n < 4; n++) {
    float d = s->inc * stack_tune[n] * exp2s((float)(c[n] + m[n]) * (1.0f / 12.0f));
    while (d > 0.2f) d *= 0.5f;
    float id = 1.0f / d, p = v->p[n], sq = r.k[2], ds = r.dk[2];
    if (sq + s->k[2] < 0.002f) {
      for (int i = 0; i < BLOCK; i++) {
        p += d;
        if (p >= 1.0f) p -= 1.0f;
        x[i] += saw(p, d, id);
      }
    } else {
      for (int i = 0; i < BLOCK; i++) {
        p += d; sq += ds;
        if (p >= 1.0f) p -= 1.0f;
        float q = p + 0.5f;
        if (q >= 1.0f) q -= 1.0f;
        x[i] += saw(p, d, id) - sq * saw(q, d, id);
      }
    }
    v->p[n] = p;
  }
  float g = 0.31f - 0.12f * s->k[2];
  for (int i = 0; i < BLOCK; i++) out[i] = softclip(g * x[i]);
}
