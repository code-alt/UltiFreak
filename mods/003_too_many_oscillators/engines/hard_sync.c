// SPDX-License-Identifier: MIT
// Hard Sync
// Sync: slave pitch, 0 to +3 octaves. Shape: saw to square. Sub: square, -1 octave.
static void sync_render(State *s, const float *in, float *out) {
  Ramp r;
  begin(s, &r);
  float mi = r.inc;
  float ra = exp2f_(3.0f * r.k[0]);
  float rb = exp2f_(3.0f * s->k[0]);
  float dra = (rb - ra) * (1.0f / BLOCK);
  float sh = r.k[1], su = r.k[2];
  float mp = s->mp, sp = s->sp, next = s->next, sub = s->sub, high = s->high, dc = s->dc;

  for (int i = 0; i < BLOCK; i++) {
    mi += r.dinc; ra += dra; sh += r.dk[1]; su += r.dk[2];
    float si = mi * ra;
    if (si > 0.25f) si = 0.25f;
    float now = next;
    next = 0.0f;
    float sw = 1.0f - sh;

    mp += mi;
    sp += si;
    int sync = mp >= 1.0f;
    float t = 0.0f, end = sp;
    if (sync) {
      mp -= 1.0f;
      t = mp / mi;
      end = sp - t * si; // slave phase at the moment of the reset
    }
    if (high == 0.0f && end >= 0.5f) { // square falls
      float u = (sp - 0.5f) / si;
      now -= 2.0f * sh * blep_now(u);
      next -= 2.0f * sh * blep_next(u);
      high = 1.0f;
    }
    if (end >= 1.0f) { // slave wraps by itself
      float u = (sp - 1.0f) / si;
      float j = 2.0f * (sh - sw);
      now += j * blep_now(u);
      next += j * blep_next(u);
      sp -= 1.0f;
      end -= 1.0f;
      high = 0.0f;
    }
    if (sync) { // master restarts the slave and flips the sub
      float before = sw * (2.0f * end - 1.0f) + sh * (1.0f - 2.0f * high);
      float j = (sh - sw) - before;
      sub = -sub;
      j += 2.0f * sub * su;
      now += j * blep_now(t);
      next += j * blep_next(t);
      sp = t * si;
      high = 0.0f;
    }
    next += sw * (2.0f * sp - 1.0f) + sh * (1.0f - 2.0f * high) + su * sub;
    dc += (now - dc) * 0.0008f; // 12 Hz
    out[i] = softclip((now - dc) * (0.62f - 0.22f * su));
  }
  s->mp = mp; s->sp = sp; s->next = next; s->sub = sub; s->high = high; s->dc = dc;
}
