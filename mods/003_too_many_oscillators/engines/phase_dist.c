// SPDX-License-Identifier: MIT
// Phase Dist
// Reads a cosine at an uneven speed, like the Casio CZ synths. Bend: from sine
// to full shape. Wave: saw, square, pulse, resonance. Detune: second line.
typedef struct { float d, id, ie; } Bend; // break point, 1 / d, 1 / (1 - d)

static inline float cosfull(float q) { // cos(2 pi q), 0 <= q <= 1
  float x = 2.0f * q - 1.0f;
  return -sinpi(0.5f - absf(x));
}

static inline Bend bend(int shape, float amt, float inc) {
  Bend b;
  float d;
  if (shape == 0) d = clampf(0.5f - 0.49f * amt, clampf(2.5f * inc, 0.0f, 0.5f), 0.5f);
  else if (shape == 1) d = clampf(1.0f - 0.97f * amt, clampf(5.0f * inc, 0.0f, 1.0f), 1.0f);
  else if (shape == 2) d = clampf(1.0f - 0.88f * amt, clampf(5.0f * inc, 0.0f, 1.0f), 1.0f);
  else {
    float m = 0.17f / inc;
    d = 1.0f + 14.0f * amt;
    if (d > m) d = m < 1.0f ? 1.0f : m;
  }
  b.d = d;
  b.id = 1.0f / d;
  b.ie = d < 0.999f ? 1.0f / (1.0f - d) : 0.0f;
  return b;
}

static inline __attribute__((always_inline)) float shape_at(int shape, float p, const Bend *b) {
  float q;
  if (shape == 0) {
    q = p < b->d ? 0.5f * p * b->id : 0.5f + 0.5f * (p - b->d) * b->ie;
    return cosfull(q > 1.0f ? 1.0f : q);
  }
  if (shape == 1) {
    float u = 2.0f * p, h = 0.0f;
    if (u >= 1.0f) { u -= 1.0f; h = 0.5f; }
    u *= b->id;
    return cosfull(h + 0.5f * (u > 1.0f ? 1.0f : u));
  }
  if (shape == 2) {
    q = p * b->id;
    return 1.25f * cosfull(q > 1.0f ? 1.0f : q);
  }
  q = p * b->d;
  q -= (float)(int)q;
  return 1.0f - (1.0f - p) * (1.0f - cosfull(q));
}

// Adds one line of 32 samples. sh is a constant in every call below, so the
// compiler makes one tight loop per pair of shapes.
typedef struct { Bend a, b, da, db; float m, dm; } Pair;

static inline __attribute__((always_inline)) float line(int sh, Pair q, float p, float inc, float dinc, float n, float dn, float *out) {
  for (int i = 0; i < BLOCK; i++) {
    inc += dinc; q.m += q.dm; n += dn;
    q.a.d += q.da.d; q.b.d += q.db.d;
    if (sh < 3) { q.a.id += q.da.id; q.b.id += q.db.id; }
    if (sh == 0) q.a.ie += q.da.ie;
    p += inc;
    if (p >= 1.0f) p -= 1.0f;
    float y = shape_at(sh, p, &q.a);
    y += (shape_at(sh + 1, p, &q.b) - y) * q.m;
    out[i] += y * n;
  }
  return p;
}

static __attribute__((noinline)) float any_line(int sh, const Pair *q, float p, float inc, float dinc, float n, float dn, float *out) {
  if (sh == 0) return line(0, *q, p, inc, dinc, n, dn, out);
  if (sh == 1) return line(1, *q, p, inc, dinc, n, dn, out);
  return line(2, *q, p, inc, dinc, n, dn, out);
}

static Bend slope(Bend x, Bend y) {
  Bend r = {(y.d - x.d) / BLOCK, (y.id - x.id) / BLOCK, (y.ie - x.ie) / BLOCK};
  return r;
}

static void phase_render(State *s, const float *in, float *out) {
  Ramp r;
  begin(s, &r);
  float x = s->k[1] * 2.9999f;
  int sh = (int)x;
  float mix = x - (float)sh, m0 = r.k[1] * 2.9999f - (float)sh;
  if (m0 < 0.0f || m0 > 1.0f) m0 = mix; // moved on to the next pair
  Pair q;
  q.a = bend(sh, r.k[0], r.inc);
  q.b = bend(sh + 1, r.k[0], r.inc);
  q.da = slope(q.a, bend(sh, s->k[0], s->inc));
  q.db = slope(q.b, bend(sh + 1, s->k[0], s->inc));
  q.m = m0;
  q.dm = (mix - m0) * (1.0f / BLOCK);
  float two0 = clampf(r.k[2] * 15.0f, 0.0f, 1.0f), two1 = clampf(s->k[2] * 15.0f, 0.0f, 1.0f);
  float n0 = 0.6f / (1.0f + 0.5f * two0), n1 = 0.6f / (1.0f + 0.5f * two1);
  for (int i = 0; i < BLOCK; i++) out[i] = 0.0f;
  s->p[0] = any_line(sh, &q, s->p[0], r.inc, r.dinc, n0, (n1 - n0) * (1.0f / BLOCK), out);
  if (two0 + two1 > 0.0f) {
    float ra = 1.0f + 0.014f * s->k[2] * s->k[2];
    s->p[1] = any_line(sh, &q, s->p[1], r.inc * ra, r.dinc * ra, two0 * n0, (two1 * n1 - two0 * n0) * (1.0f / BLOCK), out);
  }
  float dc = s->dc;
  for (int i = 0; i < BLOCK; i++) {
    dc += (out[i] - dc) * 0.0008f;
    out[i] = softclip(out[i] - dc);
  }
  s->dc = dc;
}
