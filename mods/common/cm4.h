// SPDX-License-Identifier: MIT
// Shared by the small CM4 mods (008 and up). FW_* are fixed addresses in firmware 5.0.1.
#pragma once
#include <stdint.h>

#define WORD(a) (*(volatile uint32_t *)(a))
#define FN(ret, addr, ...) ((ret(*)(__VA_ARGS__))((addr) | 1u))
#define USED __attribute__((used))

typedef struct Params Params; // one group of values: synth, FX, panel, ...
typedef struct { void *a, *b; void (*set)(Params *, uint32_t, int32_t); int32_t (*get)(Params *, uint32_t); } ParamsClass;
struct Params { const ParamsClass *c; };
#define SYNTH ((Params *)WORD(0x081ad7fc))
#define FX ((Params *)WORD(0x081ad82c))
#define PANEL ((Params *)WORD(0x081ad7f8)) // 5: the FX slot being edited

#define NOW WORD(0x10013978) // milliseconds

// Buttons, by control number
enum { PRESET_KNOB = 22, PRESET = 30, SHIFT = 39, FX_SLOT = 46 };
#define VALUE(control) (*(volatile int16_t *)(0x10007dfc + 0x60c + 2 * (control))) // of a knob: the last steps
#define HELD(control) (VALUE(control) != 0)
typedef struct { uint16_t control; uint8_t pressed; } Button;

// Screens. Mod 007 (fourth FX slot) puts its own object at +0x66c.
#define UI 0x10010834u
#define UI_FX WORD(UI + 0x66c)
typedef struct { const ParamsClass *c; const volatile uint8_t *shown; void (*next)(Params *, uint32_t); int (*refuse)(void); } FourthSlot;
static inline const FourthSlot *fourth(void) { return UI_FX && UI_FX != (uint32_t)FX ? (const FourthSlot *)UI_FX : 0; }

static inline void popup(const char *text) { FN(void, 0x0817dfe4, uint32_t, const char *, int)(UI, text, 1); }

// The preset loader and the preset in memory
typedef struct {
  uint32_t c;
  uint8_t edited, x5;
  uint16_t id;
  uint8_t x8[8];
  uint8_t snapshot[4][0xd60]; // oldest first
  uint8_t snapshots;
} Loader;
_Static_assert(__builtin_offsetof(Loader, snapshots) == 0x3590, "layout");
#define LOADER ((Loader *)0x1000bf58u)
#define PRESET_NOW ((uint8_t *)0x1000a7f8u) // synth values at 0x80, FX values at 0x240
typedef struct { uint8_t phase, x; uint16_t id; } PresetMessage; // 0 coming, 1 begin, 2 done, 4 saved
#define FW_ANNOUNCE FN(void, 0x08142080, uint32_t, const PresetMessage *, void *)
#define FW_LOAD FN(void, 0x081422b0, Loader *, uint32_t, uint32_t, uint32_t)
#define FW_SNAPSHOT FN(uint32_t, 0x081421b4, Loader *)
#define FW_RESTORE FN(uint32_t, 0x081423b8, Loader *, uint32_t)

// Settings of the mods. All share the last two bytes of the firmware's settings, which it saves but never
// uses. The upper 6 bits are a mark; without it nothing was ever set. The numbers go on behind the firmware's.
enum { SHOW = 0x70, SENSE, KEEPS, FILTERS, SAVED, SETTINGS_END };
enum { OFF, RAINBOW, FIRE, OCEAN, STARS, METER, MODES }; // SHOW
enum { BOTH, SEQUENCE, TEMPO };                         // KEEPS: what stays when Preset is pushed and turned
#define STORED (*(volatile uint16_t *)(0x1000a6f0 + 0x106))
typedef struct { uint8_t shift, top; } Bits; // SAVED: 1 = on, FILTERS: 1 = only the three stock types
static const Bits setting_bits[] = {{0, MODES - 1}, {4, 3}, {6, 2}, {9, 1}, {8, 1}};
static __attribute__((noinline, unused)) uint32_t settings(void) {
  uint32_t v = STORED;
  return (v & 0xfc00) == 0xa400 && (v & 15) < MODES ? v : 0xa400 | 1 << 8 | 1 << 4 | RAINBOW;
}
static inline __attribute__((always_inline)) uint32_t setting(uint32_t id) {
  Bits b = setting_bits[id - SHOW];
  return settings() >> b.shift & (b.top == 1 ? 1 : b.top == MODES - 1 ? 15 : 3);
}
static inline void set_setting(uint32_t id, int32_t v) {
  Bits b = setting_bits[id - SHOW];
  uint32_t mask = (b.top == 1 ? 1u : b.top == MODES - 1 ? 15u : 3u) << b.shift;
  uint32_t n = v < 0 ? 0 : v > b.top ? b.top : (uint32_t)v;
  STORED = (uint16_t)((settings() & ~mask) | n << b.shift);
  FN(void, 0x0817d97c, uint32_t)(UI); // draws the menu again
}

#define RING 24 // frames
typedef struct { // 013
  uint32_t edited, heard;
  uint32_t frame;
  uint16_t color[16], lit[16];           // step pads: wanted and lit, 5 bits per color
  uint8_t want[7], shown[7], real[7];    // matrix rows: the show, what is lit, the firmware's picture
  uint8_t count[6], ring[6], lowest, newest, peak, tick, playing;
} Show;

// Memory. The heap ends 0x450 bytes earlier and the start-up code clears the place; every
// mod that uses it carries the same two patches (see cc.py).
typedef struct {
  int16_t saved[252]; // 011: synth and FX values as stored
  uint16_t saved_id, known;
  uint32_t touched[8];
  char text[24];
  uint8_t keep, kept, turned;   // 008
  uint8_t slot_used;            // 009
  uint8_t click, comparing, tell; // 010
  uint16_t compared;
  int8_t semitones; // 012
  uint8_t keeping;  // 008
  uint32_t turned_at; // 008
  Show show;
  int16_t env_at[4]; // 015: where the four knobs are
  uint8_t env_seen;
  uint32_t locked[4]; // 010: buttons whose press was ignored
} Memory;
#define MEM ((Memory *)0x1001dbb0u)
_Static_assert(sizeof(Memory) <= 0x300, "too big");
