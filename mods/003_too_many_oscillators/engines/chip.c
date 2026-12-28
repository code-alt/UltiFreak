// SPDX-License-Identifier: MIT
// Chip
// Wave: pulse 12.5 / 25 / 50 %, 4-bit triangle, noise, metal. Arp: chord played
// as a fast arpeggio, restarts at note on. Speed: 8 to 64 steps per second.
static const uint8_t chords[8][5] = { // steps, then semitones
  {1, 0, 0, 0, 0}, {2, 0, 12, 0, 0}, {3, 0, 7, 12, 0}, {3, 0, 4, 7, 0},
  {3, 0, 3, 7, 0}, {3, 0, 5, 7, 0},  {4, 0, 4, 7, 11}, {4, 0, 3, 7, 10},
};
static const float duty[3] = {0.125f, 0.25f, 0.5f};

static void chip_render(State *s, const float *in, float *out) {
  Ramp r;
  begin(s, &r);
  int wave = (int)(s->k[0] * 5.9999f);
  const uint8_t *c = chords[(int)(s->k[1] * 7.9999f)];
  if (s->trig) { s->trig = 0; s->step = 0; s->wait = 0; }
  uint32_t len = (uint32_t)((SR / BLOCK / 8.0f) / exp2f_(3.0f * s->k[2]) + 0.5f);
  if (s->wait >= len) { s->wait = 0; s->step++; }
  s->wait++;
  if (s->step >= c[0]) s->step = 0;
  float d = clampf(s->inc * exp2f_((float)c[1 + s->step] * (1.0f / 12.0f)), 0.00001f, 0.24f);
  float p = s->p[0];
  if (wave < 3) {
    float id = 1.0f / d, w = duty[wave];
    float gain = wave == 0 ? 0.52f : 0.42f;
    for (int i = 0; i < BLOCK; i++) {
      p += d;
      if (p >= 1.0f) p -= 1.0f;
      float q = p + 1.0f - w;
      if (q >= 1.0f) q -= 1.0f;
      out[i] = gain * (saw(p, d, id) - saw(q, d, id));
    }
  } else if (wave == 3) {
    for (int i = 0; i < BLOCK; i++) {
      p += d;
      if (p >= 1.0f) p -= 1.0f;
      int sum = 0;
      for (int k = 0; k < 4; k++) { // four looks per sample soften the steps
        float q = p - 0.25f * d * (float)k;
        if (q < 0.0f) q += 1.0f;
        int n = (int)(q * 32.0f);
        sum += n > 15 ? 31 - n : n;
      }
      out[i] = 0.75f * ((float)sum * (1.0f / 30.0f) - 1.0f);
    }
  } else {
    // 15-bit shift register. Metal repeats every 93 steps, so it has a pitch.
    int tap = wave == 4 ? 1 : 6;
    float clk = clampf(d * (wave == 4 ? 32.0f : 93.0f), 0.0001f, 6.0f), iclk = 1.0f / clk;
    uint32_t x = s->rnd & 0x7fff;
    if (x == 0) x = 1;
    float t = s->clk, h = s->hold; // t = time since the last step
    for (int i = 0; i < BLOCK; i++) {
      float left = clk, y = 0.0f; // average over the sample
      while (left >= 1.0f - t) {
        y += h * (1.0f - t);
        left -= 1.0f - t;
        t = 0.0f;
        uint32_t b = (x ^ (x >> tap)) & 1;
        x = (x >> 1) | (b << 14);
        h = (x & 1) ? 0.42f : -0.42f;
      }
      t += left;
      out[i] = (y + h * left) * iclk;
    }
    s->clk = t; s->hold = h; s->rnd = x;
  }
  s->p[0] = p;
}
