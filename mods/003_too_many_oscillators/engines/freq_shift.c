// SPDX-License-Identifier: MIT
// Freq Shift
// Shift: down to the left, up to the right, slow near the middle. Feedback.
// Time: delay of the feedback, 0.3 to 21 ms; each round is shifted again.
#define LONG 2048 // delay samples; only this engine uses the second half
static const float ap1[4] = {0.6923878f, 0.9360654322959f, 0.9882295226860f, 0.9987488452737f};
static const float ap2[4] = {0.4021921162426f, 0.8561710882420f, 0.9722909545651f, 0.9952884791278f};

static inline float allpass4(float *z, const float *a, float x) { // sections in z^-2
  for (int n = 0; n < 4; n++) {
    float *q = z + 4 * n; // x1 x2 y1 y2
    float k = a[n] * a[n];
    float y = k * (x + q[3]) - q[1];
    q[1] = q[0]; q[0] = x; q[3] = q[2]; q[2] = y;
    x = y;
  }
  return x;
}

static void shift_render(State *s, const float *in, float *out) {
  Ramp r;
  begin(s, &r);
  float *dl = delay_of(s);
  float x = 2.0f * s->k[0] - 1.0f;
  if (absf(x) < 0.01f) x = 0.0f;
  float hz = x * x * x * 3000.0f + x * 2.0f;
  uint32_t dp = (uint32_t)(int32_t)(hz * (4294967296.0f / SR));
  float fb = 0.9f * r.k[1], dfb = 0.9f * r.dk[1];
  float target = 29.0f * exp2f_(6.1f * s->k[2]);
  if (s->age == 0) s->tap[0] = target;
  float d = s->tap[0], dd = clampf((target - d) * 0.1f, -16.0f, 16.0f) * (1.0f / BLOCK);
  s->tap[0] = d + dd * BLOCK;
  // until the delay line is full its old end holds other data
  if (s->age * BLOCK < LONG + BLOCK) s->age++;
  uint32_t valid = (s->age - 1) * BLOCK;
  // Near 0 Hz and 48 kHz the two all-pass paths are not 90 degrees apart and
  // add up to more than 1, so the loop would howl there: filter the feedback.
  float lp = s->lp1, dc = s->dc;
  uint32_t p = s->op[0], w = s->w;
  float hold = s->hold;
  float sn = sine32(p), cs = sine32(p + 0x40000000u), rs = sine32(dp), rc = sine32(dp + 0x40000000u); // one turn per block
  for (int i = 0; i < BLOCK; i++) {
    fb += dfb; d += dd;
    uint32_t k = (uint32_t)d;
    float old = 0.0f;
    if (k + 1 < valid) {
      float a0 = dl[(w - k) & (LONG - 1)];
      old = a0 + (dl[(w - k - 1) & (LONG - 1)] - a0) * (d - (float)k);
    }
    lp += (old - lp) * 0.55f; // 12 kHz
    dc += (lp - dc) * 0.0065f; // 100 Hz
    float u = in[i] + fb * softclip(lp - dc);
    float a = allpass4(s->ap, ap1, u);
    float b = allpass4(s->ap + 16, ap2, u);
    float a1 = hold;
    hold = a; // the first path is one sample late by design
    float t = cs * rc - sn * rs;
    sn = sn * rc + cs * rs;
    cs = t;
    float y = a1 * cs + b * sn;
    w = (w + 1) & (LONG - 1);
    dl[w] = y;
    out[i] = y;
  }
  s->op[0] = p + BLOCK * dp; s->w = w; s->hold = hold; s->lp1 = lp; s->dc = dc;
}
