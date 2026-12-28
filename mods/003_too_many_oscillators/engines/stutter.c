// SPDX-License-Identifier: MIT
// Stutter
// Keeps the start of every note and repeats it: rolls, buzzes, bouncing balls.
// Length: of one repeat, 5 to 115 ms. Bend: each repeat a little lower and
// slower or higher and faster; steady in the middle. Fade: none to quick.
#define CLIP (POOL * 2) // 16-bit samples at half rate
typedef struct { uint32_t n, run, live; float pos, len, speed, gain, last, old; } Stutter;

static void stutter_render(State *s, const float *in, float *out) {
  Ramp r;
  begin(s, &r);
  PRIV(Stutter, v);
  int16_t *clip = (int16_t *)pool_of(s);
  float x[HALF], y[HALF];
  down2(in, x);
  if (s->trig || !v->run) {
    s->trig = 0;
    v->old = v->last;
    v->n = 0;
    v->run = v->live = 1;
    v->pos = 0.0f;
    v->speed = v->gain = 1.0f;
  }
  float len = 240.0f * exp2f_(4.52f * s->k[0]); // 5 to 115 ms
  if (len > (float)(CLIP - 2)) len = (float)(CLIP - 2);
  float b = 2.0f * s->k[1] - 1.0f;
  b = absf(b) < 0.04f ? 0.0f : b - (b > 0.0f ? 0.04f : -0.04f);
  float bend = exp2s(0.35f * b), fade = 1.0f - 0.55f * s->k[2] * s->k[2];
  if (v->live) v->len = len;
  uint32_t n = v->n, live = v->live;
  float pos = v->pos, speed = v->speed, gain = v->gain, l = v->len, old = v->old;
  for (int i = 0; i < HALF; i++) {
    if (n < CLIP) clip[n++] = (int16_t)(clampf(x[i], -1.99f, 1.99f) * 16384.0f);
    if (pos >= l) { // next repeat
      pos = 0.0f;
      live = 0;
      l = len;
      speed = clampf(speed * bend, 0.25f, 6.0f);
      gain *= fade;
      if (gain < 0.0005f) gain = 0.0f;
    }
    uint32_t k = (uint32_t)pos;
    float a = clip[k], f = pos - (float)k;
    if (k + 1 < n) a += ((float)clip[k + 1] - a) * f;
    float left = (l - pos) * (1.0f / 48.0f), e = left < 1.0f ? left : 1.0f; // 1 ms fade out
    if (!live && pos < 24.0f) e *= pos * (1.0f / 24.0f);
    old *= 0.98f; // what sounded before the note
    y[i] = a * (1.0f / 16384.0f) * gain * e + old;
    pos += speed;
  }
  v->n = n; v->live = live; v->pos = pos; v->speed = speed; v->gain = gain; v->len = l; v->old = old;
  up2(y, out, &v->last);
}
