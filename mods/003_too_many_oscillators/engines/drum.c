// SPDX-License-Identifier: MIT
// Drum
// Kit, Tone, Decay. The note picks the drum, the same twelve in every octave:
// C kick, C# rim, D snare, D# clap, E cowbell, F low tom, F# closed hat,
// G mid tom, G# shaker, A high tom, A# open hat, B crash. Octaves above or
// below middle C play the kit tuned higher or lower.
enum { KICK, RIM, SNARE, CLAP, COWBELL, LOWTOM, CLOSED, MIDTOM, SHAKER, HIGHTOM, OPEN, CRASH };
typedef struct {
  float ft, st, tt, lt, dt; // tone: Hz, pitch fall (times ft), its time, level, decay (s)
  float fn, kn, ln, dn;     // noise: filter Hz, 1 / Q, level, decay
  float fm, lm, dm;         // metal: Hz, level, decay
} Hit;
static const Hit hits[12] = {
  {50.0f, 4.5f, 0.018f, 1.00f, 0.170f, 3000.0f, 1.2f, 0.25f, 0.004f, 0.0f, 0.0f, 0.1f},
  {780.0f, 0.5f, 0.003f, 0.80f, 0.014f, 3400.0f, 0.5f, 0.70f, 0.007f, 0.0f, 0.0f, 0.1f},
  {185.0f, 0.8f, 0.012f, 0.60f, 0.070f, 3800.0f, 1.3f, 1.30f, 0.085f, 0.0f, 0.0f, 0.1f},
  {0.0f, 0.0f, 0.010f, 0.00f, 0.010f, 1300.0f, 0.55f, 2.20f, 0.065f, 0.0f, 0.0f, 0.1f},
  {0.0f, 0.0f, 0.010f, 0.00f, 0.010f, 1000.0f, 1.0f, 0.00f, 0.010f, 541.0f, 0.55f, 0.110f},
  {88.0f, 0.9f, 0.040f, 0.95f, 0.200f, 900.0f, 1.0f, 0.15f, 0.020f, 0.0f, 0.0f, 0.1f},
  {0.0f, 0.0f, 0.010f, 0.00f, 0.010f, 9500.0f, 0.9f, 0.45f, 0.018f, 420.0f, 0.55f, 0.022f},
  {128.0f, 0.9f, 0.035f, 0.90f, 0.160f, 1200.0f, 1.0f, 0.15f, 0.018f, 0.0f, 0.0f, 0.1f},
  {0.0f, 0.0f, 0.010f, 0.00f, 0.010f, 6800.0f, 0.6f, 1.10f, 0.035f, 0.0f, 0.0f, 0.1f},
  {186.0f, 0.9f, 0.030f, 0.85f, 0.130f, 1600.0f, 1.0f, 0.15f, 0.015f, 0.0f, 0.0f, 0.1f},
  {0.0f, 0.0f, 0.010f, 0.00f, 0.010f, 9500.0f, 0.9f, 0.35f, 0.150f, 420.0f, 0.55f, 0.190f},
  {0.0f, 0.0f, 0.010f, 0.00f, 0.010f, 7000.0f, 1.3f, 0.80f, 0.450f, 317.0f, 0.40f, 0.600f},
};
typedef struct {
  float tune, fall, skin, ring;      // pitch, pitch fall, decay of kick and toms, of the rest
  float bright, hiss, fm, ratio;     // filters, noise level, inharmonic part of the tone
  float drive, hold, steps;          // saturation, sample rate divider, levels (0: off)
} Kit;
static const Kit kits[6] = {
  {0.90f, 0.65f, 2.60f, 1.00f, 0.90f, 0.80f, 0.0f, 1.00f, 1.1f, 1.0f, 0.0f},  // Deep
  {1.05f, 1.60f, 1.00f, 1.10f, 1.10f, 1.15f, 0.0f, 1.00f, 2.0f, 1.0f, 0.0f},  // Punch
  {1.15f, 0.50f, 0.85f, 1.35f, 0.75f, 1.20f, 0.7f, 1.59f, 1.2f, 1.0f, 0.0f},  // Live
  {1.00f, 1.00f, 0.80f, 0.75f, 0.85f, 1.20f, 0.0f, 1.00f, 2.6f, 5.0f, 20.0f}, // Crunch
  {1.25f, 1.20f, 1.10f, 1.40f, 1.25f, 0.90f, 2.6f, 2.37f, 1.6f, 1.0f, 0.0f},  // Metal
  {1.80f, 1.30f, 0.45f, 0.45f, 1.30f, 0.90f, 1.4f, 2.00f, 1.4f, 9.0f, 7.0f},  // Toy
};

// Drum and octave (5 = from middle C) for a pitch.
static uint32_t which(float hz, int *octave) {
  static const float semi[12] = {1.0f, 1.059463f, 1.122462f, 1.189207f, 1.259921f, 1.334840f, 1.414214f, 1.498307f, 1.587401f, 1.681793f, 1.781797f, 1.887749f};
  float x = clampf(hz * (1.0f / 7.9431f), 1.0f, 2000.0f); // C-1 less half a semitone
  int o = 0;
  while (x >= 2.0f) { x *= 0.5f; o++; }
  uint32_t n = 11;
  while (n > 0 && x < semi[n]) n--;
  *octave = o;
  return n;
}

static void drum_render(State *s, const float *in, float *out) {
  static const float ratio[6] = {1.0f, 1.342f, 1.2312f, 1.6532f, 1.9523f, 2.1523f};
  Ramp r;
  begin(s, &r);
  // The pitch may arrive a moment after the trigger: look again for 1.3 ms.
  if (s->trig || s->age < 4) {
    int o;
    uint32_t n = which(s->hz, &o);
    if (s->trig || n != s->hit || o != s->oct) {
      s->hit = n;
      s->oct = o;
      s->hz0 = s->hz > 1.0f ? s->hz : 1.0f;
      s->e1 = s->e2 = s->e3 = s->em = 1.0f;
      for (int i = 0; i < 6; i++) s->op[i] = 0;
      s->choke = 0;
      if (s->trig) s->age = 0;
      s->wait = 0;
      if (n == CLOSED) s->choke_others = 1;
    }
    s->trig = 0;
  }
  s->age++;
  const Hit *h = &hits[s->hit];
  const Kit *q = &kits[(int)(s->k[0] * 5.9999f)];
  float tone = exp2f_(2.4f * s->k[1]) * 0.43528f; // 0.44 to 2.3, 1 in the middle
  float len = exp2f_(4.4f * s->k[2]) * 0.21764f;  // 0.22 to 4.6
  float tune = q->tune * exp2f_(8.0f + clampf((float)(s->oct - 5) * 0.33333f, -1.0f, 1.34f)) * (1.0f / 256.0f);
  tune *= clampf(s->hz / s->hz0, 0.25f, 4.0f); // bends and vibrato
  float skin = s->hit == KICK || s->hit == LOWTOM || s->hit == MIDTOM || s->hit == HIGHTOM ? q->skin : 1.0f;
  float ring = q->ring;
  if (s->choke) { ring *= 0.05f; }
  uint32_t rnd = s->rnd;
  float x[BLOCK];
  for (int i = 0; i < BLOCK; i++) x[i] = 0.0f;

  if (h->lt > 0.0f && s->e1 > 0.0f) { // skin: sine with a falling pitch, FM for the overtones
    float e = s->e1, p = s->e2;
    float de = decay(&s->e1, h->dt * skin * len), dp = decay(&s->e2, h->tt);
    float w = clampf(h->ft * tune * (1.0f / SR), 0.00001f, 0.1f) * 4294967296.0f;
    float fall = h->st * q->fall * tone, lt = h->lt, fm = clampf(q->fm * tone, 0.0f, 3.0f);
    uint32_t a = s->op[0], b = s->op[1];
    for (int i = 0; i < BLOCK; i++) {
      e += de; p += dp;
      float f = w * (1.0f + fall * p);
      if (f > 858993459.0f) f = 858993459.0f;
      a += (uint32_t)f;
      float y;
      if (fm > 0.0f) {
        b += (uint32_t)(f * 0.5f * q->ratio) << 1;
        y = sine32(a + radians(fm * e * sine32(b)));
      } else {
        y = sine32(a);
      }
      x[i] = lt * e * y;
    }
    s->op[0] = a; s->op[1] = b;
  }
  if (h->ln > 0.0f && s->e3 > 0.0f) { // noise
    float gate = 1.0f;
    if (s->hit == CLAP) { // three short bursts 10 ms apart, then the tail
      uint32_t t = s->wait < 90 ? s->wait % 30 : s->wait - 90;
      gate = s->wait < 90 ? 1.0f - (float)t * (1.0f / 32.0f) : 1.0f;
      if (s->wait < 90) s->e3 = 1.0f;
      if (s->wait < 100000) s->wait++;
    } else if (s->hit == SHAKER) { // soft start, 6 ms
      gate = s->wait < 18 ? (float)(s->wait + 1) * (1.0f / 18.0f) : 1.0f;
      if (s->wait < 18) { s->e3 = 1.0f; s->wait++; }
    }
    float e = s->e3, de = decay(&s->e3, h->dn * ring * (s->hit == KICK ? 1.0f : len));
    float ga = s->g1, dg = (gate - ga) * (1.0f / BLOCK);
    s->g1 = gate;
    float g = clampf(h->fn * q->bright * tone * (0.6f + 0.4f * tune) * (3.14159f / SR), 0.005f, 0.75f);
    float l = h->ln * q->hiss * (1.0f / 2147483648.0f), z[2] = {s->flt[0], s->flt[1]};
    for (int i = 0; i < BLOCK; i++) {
      e += de; ga += dg;
      x[i] += l * e * ga * band(z, (float)(int32_t)noise(&rnd), g, h->kn);
    }
    s->flt[0] = z[0]; s->flt[1] = z[1];
  }
  if (h->lm > 0.0f && s->em > 0.0f) { // metal: detuned squares through band-passes
    float e = s->em, de = decay(&s->em, h->dm * ring * len);
    int n = s->hit == COWBELL ? 2 : 6;
    float f = h->fm * tune, g, g2 = 0.0f, k = 0.8f;
    if (n == 2) g = clampf(f * 1.6f * tone * (3.14159f / SR), 0.005f, 0.75f);
    else { g = clampf(8200.0f * q->bright * tone * (3.14159f / SR), 0.02f, 0.75f); g2 = g * 1.15f > 0.8f ? 0.8f : g * 1.15f; }
    uint32_t d[6], *o = s->op;
    for (int j = 0; j < n; j++) d[j] = (uint32_t)(clampf(f * (n == 2 ? (j ? 1.481f : 1.0f) : ratio[j]) * (1.0f / SR), 0.00001f, 0.4f) * 4294967296.0f);
    float l = h->lm * (n == 2 ? 0.8f : 0.55f), *z = s->flt + 2;
    for (int i = 0; i < BLOCK; i++) {
      e += de;
      int c = 0;
      for (int j = 0; j < n; j++) { o[j] += d[j]; c += 1 - (int)(o[j] >> 31) * 2; }
      float y = band(z, (float)c, g, k);
      if (n == 6) y = 1.5f * band(z + 2, y, g2, k);
      x[i] += l * e * y;
    }
  }
  s->rnd = rnd;

  float drive = q->drive, post = 0.9f / softclip(drive * 0.95f);
  if (post > 0.9f) post = 0.9f;
  if (q->steps > 0.0f) {
    float c = s->clk, hold = s->hold, step = 1.0f / q->hold, is = 1.0f / q->steps;
    for (int i = 0; i < BLOCK; i++) {
      c += step;
      if (c >= 1.0f) {
        c -= 1.0f;
        float y = softclip(drive * x[i]) * q->steps;
        hold = (float)(int)(y + (y < 0.0f ? -0.5f : 0.5f)) * is;
      }
      out[i] = post * hold;
    }
    s->clk = c; s->hold = hold;
  } else {
    for (int i = 0; i < BLOCK; i++) out[i] = post * softclip(drive * x[i]);
  }
}
