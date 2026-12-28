// SPDX-License-Identifier: MIT
// Light show: while something sounds, the matrix lights and the unused step pads follow the voices.
// Light Show and Light Sens choose the picture and how easily it reacts: in Utility > Misc, or with
// mod 015 in Utility > Mod Settings.
// The firmware's own light states are only read. Whatever it lights itself always wins.
#include "cm4.h"

#define VOICES 6
typedef struct { uint8_t on, note, x2, velocity, x4[8], count; uint8_t x13[7]; } Voice; // the firmware's voice table
_Static_assert(sizeof(Voice) == 20, "layout");
#define VOICE ((const volatile Voice *)0x10009034u)
#define VOLUME(v) WORD(0x3800044cu + 0x30 * (v)) // the voice's volume, envelope included: a float, 0 to 1

#define PAGE WORD(0x1000bf40)
#define HOME 0x8u
#define SEQUENCER 0x2000000u
#define MATRIX_SENT ((const volatile uint8_t *)(0x1000a494u + 0x39)) // 7 rows of 7, only on or off
#define RGB(id) ((const volatile uint8_t *)(0x100103ccu + 0x221 + 3 * ((id) - 0x79)))
enum { PAD_OFF = 0x79, STEP = 0x9e, STEPS_END = 0xb3 }; // 16 steps, 4 pages, length

static int min(int a, int b) { return a < b ? a : b; }
static int abs_(int a) { return a < 0 ? -a : a; }
static int wave(uint32_t t, uint32_t period, int depth) { // triangle, -depth to depth
  int p = (int)(t % period) * 4 * depth / (int)period;
  return p < depth ? p : p < 3 * depth ? 2 * depth - p : p - 4 * depth;
}
static int loudness(uint32_t f, int sense) { // float 0 to 1 -> 0 to 255, quiet parts lifted
  int e = 143 - sense - (int)(f >> 23 & 255);
  if (f >> 31 || e > 23) return 0;
  int x = e < 0 ? 255 : min((int)((f & 0x7fffff) | 0x800000) >> e, 255);
  return 255 - (255 - x) * (255 - x) / 255;
}
static int channel(int h) { // color wheel of 1536 steps
  h = abs_((h + 768) % 1536 - 768);
  return h < 256 ? 255 : h < 512 ? 511 - h : 0;
}

static uint32_t noise(uint32_t place, uint32_t time) { // 0 to 255
  uint32_t x = place * 2654435761u + time * 2246822519u;
  x = (x ^ x >> 15) * 3266489917u;
  return (x ^ x >> 13) * 668265263u >> 24;
}

// The menu asks for a value, changes it by the steps turned and stores it
#define FW_GET FN(int32_t, 0x081331e8, Params *, uint32_t)
#define FW_SET FN(void, 0x081348ac, Params *, uint32_t, int32_t)
USED int32_t get(Params *p, uint32_t id) { return id - SHOW < 2 ? (int32_t)setting(id) : FW_GET(p, id); }
USED void set(Params *p, uint32_t id, int32_t v) {
  if (id - SHOW < 2) set_setting(id, v);
  else FW_SET(p, id, v);
}
USED const char *value_text(uint32_t ui, uint32_t id, int32_t v) {
  (void)ui;
  static const char show[MODES][8] = {"Off", "Rainbow", "Fire", "Ocean", "Stars", "Meter"}, sense[4][8] = {"Low", "Medium", "High", "Max"};
  return id == SHOW ? show[v < MODES ? v : 0] : sense[v & 3];
}
__asm__(".global text_hook\n.thumb_func\ntext_hook:\n  sub.w r12, r1, #0x70\n  cmp.w r12, #2\n  blo.w value_text\n  push {r3, lr}\n  cmp r1, #0x2f\n"
        "  movw r12, #0xa691\n  movt r12, #0x0817\n  bx r12\n");
// Reset Settings: these two as well
__asm__(".global reset_hook\n.thumb_func\nreset_hook:\n  movw r3, #0xa7f6\n  movt r3, #0x1000\n  movs r2, #0\n  strh r2, [r3]\n"
        "  ldr.w r3, [r6, #0xac]\n  bx lr\n");

typedef struct { uint32_t length; const char *name; uint16_t type, id; } Entry;
static const Entry show_entry = {10, "Light Show", 0, SHOW}, sense_entry = {10, "Light Sens", 0, SENSE};
USED const uint32_t *const misc_menu[] = { // the firmware's Misc menu and two more; its class for five entries is in front
    (const uint32_t *)0x081b4908, (const uint32_t *)4, (const uint32_t *)0x081b4914, (const uint32_t *)0x601, (const uint32_t *)0x100123f8,
    (const uint32_t *)0x081b4da8, (const uint32_t *)&show_entry, (const uint32_t *)&sense_entry, (const uint32_t *)0x081b4bd0, (const uint32_t *)0x081b5288};
static int choosing(void) { // while one of them is open the show runs, to try it
  uint32_t menu = WORD(UI + 0x6a0);
  const Entry *e = FN(const Entry *, WORD(WORD(menu) + 0x28), uint32_t)(menu);
  return e && !(e->type & 0xff) && e->id - SHOW < 2u;
}

static void matrix_light(uint32_t id, uint8_t on) { FN(void, 0x081a70c8, uint32_t *, uint8_t *)(&id, &on); }
static void pad_light(uint16_t id, uint32_t c) {
  uint8_t rgb[4] = {c >> 7 & 0xf8, c >> 2 & 0xf8, c << 3 & 0xf8, 0};
  FN(void, 0x081a6e1c, uint16_t *, uint8_t *)(&id, rgb);
}

// One picture, about 28 times a second
static int draw(Show *s) {
  int level[VOICES], force[VOICES], x[VOICES], y[VOICES], bar[7], loudest = 0, rings = 0;
  uint32_t t = ++s->frame, mode = setting(SHOW), sense = setting(SENSE);
  for (int v = 0; v < VOICES; v++) {
    const volatile Voice *k = &VOICE[v];
    int n = k->note;
    level[v] = loudness(VOLUME(v), (int)sense);
    force[v] = min(k->velocity << sense, 255);
    if (level[v] > loudest) loudest = level[v];
    if (s->ring[v]) s->ring[v]--;
    if (k->count != s->count[v]) {
      s->count[v] = k->count;
      if (k->on) {
        s->ring[v] = RING, s->newest = (uint8_t)v;
        if (!s->playing) s->lowest = (uint8_t)(n > 18 ? n - 18 : 0), s->playing = 1; // the first note starts in the middle
      }
    }
    rings |= s->ring[v];
    // three octaves across, a window that follows the notes
    if (level[v] > 4 || s->ring[v]) {
      if (n < s->lowest) s->lowest = (uint8_t)n;
      if (n > s->lowest + 36) s->lowest = (uint8_t)(n - 36);
    }
    x[v] = (n - s->lowest) * 240 / 36; // in 16ths of a pad
    y[v] = 48 + wave(t + 31 * (uint32_t)v, 170 + 23 * (uint32_t)v, 34);
    for (int c = 0; c < 7; c++) {
      int b = level[v] * (70 - abs_(c * 40 - x[v])) / 70;
      if (b < 0) b = 0;
      if (!v || b > bar[c]) bar[c] = b;
    }
  }
  s->peak = (uint8_t)(loudest > s->peak ? loudest : s->peak > 3 ? s->peak - 3 : 0);

  for (int i = 0; i < 49; i++) {
    int cx = i % 7, px = cx * 16, py = i / 7 * 16, up = 6 - i / 7, on = 0;
    if (mode == RAINBOW) { // a drifting blob for every voice, a ring for the newest note, sparks
      int most = 0, sum = 0;
      for (int v = 0; v < VOICES; v++) {
        int dx = px - x[v] * 2 / 5 - wave(t + 57 * (uint32_t)v, 230 + 17 * (uint32_t)v, 10), dy = py - y[v], d = dx * dx + dy * dy;
        int a = level[v] * 560 / (d + 100), r = (RING - s->ring[v]) * 6;
        sum += a;
        if (a > most) most = a;
        if (v == s->newest && s->ring[v] && r > 14 && d > (r - 6) * (r - 6) && d < (r + 6) * (r + 6)) on = 1;
      }
      on |= most + (sum - most) / 6 > 255 || (int)noise((uint32_t)i, t >> 2) < loudest >> 5;
    } else if (mode == FIRE) { // flames, and sparks that fly up from them
      int flame = bar[cx] * (int)(130 + noise((uint32_t)cx, t >> 1) / 2) >> 8;
      on = flame > up * 34 + 12 || (up > 2 && (int)noise((uint32_t)cx + 9, (t >> 1) - (uint32_t)up) < bar[cx] >> 4);
    } else if (mode == OCEAN) { // two waves
      int swell = 8 + loudest / 9, a = py - 48 - wave(t * 2 + (uint32_t)cx * 14, 96, swell), b = py - 48 - wave(t + 400 - (uint32_t)cx * 11, 70, swell);
      on = loudest > 4 && (abs_(a) < 9 || (loudest > 90 && abs_(b) < 7));
    } else if (mode == STARS) on = (int)noise((uint32_t)i, (t + (uint32_t)i * 5) >> 3) < loudest / 5;
    else if (mode == METER) on = bar[cx] > up * 36 + 8;
    if (on) s->want[i / 7] |= 1u << cx;
    else s->want[i / 7] &= ~(1u << cx);
  }

  for (int i = 0; i < 16; i++) {
    int glow = 0, c[3], hue = 0, white = 0; // what the voices give this pad, and its color
    for (int v = 0; v < VOICES; v++) {
      int d = abs_(i * 16 - x[v]), r = abs_(d - (RING - s->ring[v]) * 11);
      if (d < 40) glow += level[v] * (40 - d) * (40 - d) / 1600;
      if (s->ring[v] && r < 16) glow += (16 - r) * s->ring[v] * force[v] / (RING * 24);
    }
    uint32_t p = t + (uint32_t)i * 9;
    if (mode == RAINBOW) glow += loudest * (24 + wave(p, 90, 20)) >> 8, hue = (int)(t * 2) + i * 96; // one slowly turning color wheel
    else if (mode == FIRE) glow = (glow + loudest / 4) * (int)(150 + noise((uint32_t)i, t >> 1) * 2 / 5) >> 8;
    else if (mode == OCEAN) glow = glow * 3 / 4 + (loudest * (70 + wave(t * 2 + 960 - (uint32_t)i * 12, 96, 60)) >> 8), hue = 860 + wave(p, 280, 150);
    else if (mode == STARS) {
      int star = wave(t + (uint32_t)i * 37, 50 + (uint32_t)(i * 7 % 5) * 11, 128) - 40;
      glow = glow / 2 + (star > 0 ? loudest * star / 88 : 0), hue = i * 389 + (int)t, white = 110;
    } else { // a level meter with a mark at the last peak
      int part = loudest - i * 16;
      glow = part > 15 ? 170 : part > 0 ? part * 11 : 0;
      if (s->peak > 8 && s->peak >> 4 == i) glow = 255;
      hue = i < 9 ? 512 : i < 13 ? 256 : 0;
    }
    glow = min(glow, 255);
    for (int k = 0; k < 3; k++) c[k] = white + channel(hue + 512 * (3 - k)) * (255 - white) / 255;
    if (mode == FIRE) c[0] = min(glow * 2, 255), c[1] = glow > 90 ? (glow - 90) * 5 / 4 : 0, c[2] = 0, glow = 255; // hotter: more yellow
    uint32_t color = 0;
    for (int k = 0; k < 3; k++) color = color << 5 | (uint32_t)(c[k] * glow * 13 + 32512) / 65025;
    s->color[i] = (uint16_t)color;
  }
  return loudest > 4 || rings;
}

// Runs in the place of the matrix lights' own task, every 7 ms
USED uint32_t lights(uint32_t task) {
  uint32_t result = FN(uint32_t, 0x08133de8, uint32_t)(task), now = NOW, page = PAGE;
  Show *s = &MEM->show;
  if (now < 5000) return result; // still starting

  // Has the firmware changed a matrix light? Then somebody edits: its picture for two seconds.
  uint8_t real[7];
  for (int r = 0; r < 7; r++) {
    uint8_t m = 0;
    for (int c = 0; c < 7; c++) m |= (MATRIX_SENT[7 * r + c] != 0) << c;
    real[r] = m;
    uint8_t changed = m ^ s->real[r];
    if (changed) s->edited = now, s->shown[r] = (s->shown[r] & ~changed) | (m & changed), s->real[r] = m;
  }
  int trying = !(page & (HOME | SEQUENCER)) && choosing(), show = setting(SHOW) != OFF;
  int pads = show && (page & HOME || trying) && (RGB(PAD_OFF)[0] | RGB(PAD_OFF)[1] | RGB(PAD_OFF)[2]);
  for (int i = STEP; i < STEPS_END; i++) pads = pads && !(RGB(i)[0] | RGB(i)[1] | RGB(i)[2]);

  if (++s->tick > 4) {
    s->tick = 0;
    if (draw(s)) s->heard = now, s->playing = 1;
    else if (now - s->heard > 2000) s->playing = 0;
  }
  int matrix = show && s->playing && (page & (HOME | SEQUENCER) || trying) && now - s->edited > 2000;

  // The changes, a few at a time: the line also carries the firmware's own messages
  int left = 8;
  for (int i = 0; i < 49 && left; i++) {
    uint8_t *r = &s->shown[i / 7], bit = 1u << i % 7, want = (matrix ? s->want : s->real)[i / 7];
    if ((*r ^ want) & bit) *r ^= bit, matrix_light((uint32_t)i, want & bit), left--;
  }
  for (int i = 0; i < 16 && left; i++) {
    const volatile uint8_t *own = RGB(STEP + i);
    uint16_t want = pads && s->playing ? s->color[i] : 0;
    if (s->lit[i] == want) continue;
    s->lit[i] = want;
    if (own[0] | own[1] | own[2]) continue; // the firmware has just lit it
    pad_light((uint16_t)(STEP + i), want), left--;
  }
  return result;
}