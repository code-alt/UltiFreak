// SPDX-License-Identifier: MIT
// Mod 015, control core (CM4): Shift + Attack, Decay, Sustain, Release. The values are kept in four
// numbers of the preset that the firmware saves but never uses, 0 = off.
#include "cm4.h"

#define APP WORD(0x081ad830)
#define FW_SETTINGS ((Params *)WORD(0x081ad814))
#define FW_SPRINTF FN(int, 0x0812c7b0, char *, const char *, ...)
#define CENTER 16384

typedef struct { uint16_t control; int16_t value; } Turn;
typedef struct { uint32_t c, mode; int16_t last[3]; uint8_t caught, seen; } Pickup; // the firmware's class, one knob used
typedef struct { uint32_t knob; int16_t value; uint8_t bipolar; } Move;

static const uint8_t params[] = {7, 8, 9, 17}; // Opt1-3 of oscillator 1, Opt1 of oscillator 2
static const char *const titles[] = {"Env Delay", "Env Hold", "Sustain Slope", "Release Delay"};

// Knob position <-> stored value. Slope: 1 to 16383 = fade, from 16385 on = rise, 0 = off (center)
static int32_t stored(uint32_t i, int32_t at) {
  if (i != 2) return at < 200 ? 0 : at;
  int32_t d = at - CENTER;
  return d > -700 && d < 700 ? 0 : d > 0 ? at : -d > 16383 ? 16383 : -d;
}
static int32_t position(uint32_t i, int32_t v) { return i != 2 || v > CENTER ? v : CENTER - v; }

static void tell(uint32_t i, int32_t v) {
  char t[40];
  const char *way = "";
  uint32_t a = (uint32_t)v, ms;
  if (i == 2) { // as in audio.c
    way = a < CENTER ? "Fade " : "Rise ";
    uint32_t y = (a & 0x3fff) * 2, y2 = y * y >> 15;
    ms = 1000000 / (30 + ((300 * y + 10000 * (y2 * y2 >> 15)) >> 15));
  } else
    ms = (200 * a + 9800 * ((a * a >> 15) * a >> 15)) >> 15;
  if (!v) FW_SPRINTF(t, "%s\nOff", titles[i]);
  else if (ms < 1000) FW_SPRINTF(t, "%s\n%s%d ms", titles[i], way, ms);
  else FW_SPRINTF(t, "%s\n%s%d.%d s", titles[i], way, (ms + 50) / 1000, (ms + 50) % 1000 / 100);
  popup(t);
}

// Every knob comes along here, after the firmware's own combinations with Shift
USED void knob(uint32_t ui, const Turn *t) {
  uint32_t i = t->control - 14u, bit = 1u << (i & 3);
  int32_t now = t->value;
  if (i > 3) goto stock;
  int32_t before = MEM->env_at[i], seen = MEM->env_seen & bit;
  MEM->env_at[i] = (int16_t)now;
  MEM->env_seen |= (uint8_t)bit;
  if (!HELD(SHIFT) || FW_SETTINGS->c->get(FW_SETTINGS, 6) < CENTER) goto stock; // the same condition as for Shift + Rise
  int32_t v = SYNTH->c->get(SYNTH, params[i]);
  // The firmware's own way to pick up a knob whose value is somewhere else
  uint32_t firmware = WORD(APP + 0x4c);
  Pickup p;
  p.c = WORD(firmware);
  p.mode = WORD(firmware + 4);
  p.last[0] = (int16_t)before;
  p.caught = seen && stored(i, before) == v;
  p.seen = seen != 0;
  Move m = {0, (int16_t)now, 0};
  int16_t to = (int16_t)position(i, v);
  if (((int (*)(Pickup *, const Move *, int16_t *))WORD(p.c))(&p, &m, &to)) v = stored(i, to);
  SYNTH->c->set(SYNTH, params[i], v);
  tell(i, v);
  // The plain knob has to be picked up again as well
  uint32_t plain = WORD(APP + 0x48), k = t->control - 7u;
  *(volatile int16_t *)(plain + 8 + 2 * k) = (int16_t)now;
  *(volatile uint16_t *)(plain + 0x22) &= (uint16_t)~(1u << k);
  *(volatile uint16_t *)(plain + 0x24) |= (uint16_t)(1u << k);
  return;
stock:
  FN(void, 0x081439a0, uint32_t, const Turn *)(ui, t);
}
