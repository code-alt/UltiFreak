// SPDX-License-Identifier: MIT
// Two more entries in the Utility menu:
// Mod Settings: options of the mods in this package.
// Mod Guide: a click shows how to use a mod, turning goes on to the next one.
#include "cm4.h"

// An entry of a menu. The mod is in the package if the word at `place` is no longer the original one.
// Pages are entries of type 12, which the firmware does not use; settings are its type 0.
enum { SUBMENU = 1, PAGE_TYPE = 12 << 1 };
typedef struct { uint32_t length; const char *name; uint16_t type, id; const char *text; uint32_t place, original; } Entry;
#define PAGE(name, place, original, text) {sizeof(name) - 1, name, PAGE_TYPE, 0, text, place, original}
#define SETTING(name, id, ...) {sizeof(name) - 1, name, 0, id, 0, __VA_ARGS__}
static const Entry options[] = {
    SETTING("Push Turn Keeps", KEEPS, 0x081425e8, 0xf5069501),
    SETTING("Filter Types", FILTERS, 0x081891d4, 0x2b0033cf),
    SETTING("Saved Values", SAVED, 0x08142384, 0xf7ff3008),
    SETTING("Light Show", SHOW, 0x0817a68c, 0x292fb508),
    SETTING("Light Sens", SENSE, 0x0817a68c, 0x292fb508),
    {0},
};
static const Entry pages[] = { // three lines of up to 128 pixels
    PAGE("Keep Sequence", 0x081425e8, 0xf5069501, "Push + turn Preset:\nnext sound, keeping\nseq, tempo or both"),
    PAGE("Compare Edits", 0x08144464, 0xff4cf04a, "Shift + click Preset:\nflips between saved\nand edited sound"),
    PAGE("Transpose", 0x08134520, 0xb2613430, "Shift + Octave:\none semitone.\nBoth Octaves: reset"),
    PAGE("FX Order", 0x08144450, 0xf0444629, "Hold FX slot button,\nturn FX Type: moves\nthe effect"),
    PAGE("FX Slot 4", 0x08135f20, 0xb083b5f0, "FX slot button: goes\n1, 2, 3, 4. In slot 4\nall 3 lights are on"),
    PAGE("MIDI Channel", 0x08145400, 0xf7fe8006, "Shift + step 1-16:\nMIDI output channel,\nsaved at once"),
    PAGE("Filter Types", 0x081891d4, 0x2b0033cf, "Filter Type button:\nLP, BP, HP, Notch,\nLP1, HP1, Notch2"),
    PAGE("Env Shapes", 0x081440f0, 0xfc56f7ff, "Shift + ADSR knobs:\nDelay, Hold, Slope,\nRelease Delay"),
    PAGE("Fast LFOs", 0x0818e1e4, 0xfa7ef7ff, "LFO Rate: stop at 100,\nthen go on to 784 Hz.\nSync must be off"),
    PAGE("Saved Values", 0x08142384, 0xf7ff3008, "Turn a knob back:\n\"=\" appears at the\nsaved value"),
    PAGE("More Osc Types", 0x0815c2c0, 0x4ff0e92d, "Osc Type: turn on\npast the stock types,\nfor both oscillators"),
    PAGE("More Effects", 0x08166a2c, 0xf9b04b06, "FX Type: turn on\npast Vocoder Ext\nfor seven more"),
    PAGE("Light Show", 0x0817a68c, 0x292fb508, "See Mod Settings:\nLight Show and\nLight Sens"),
    {0},
};

static const Entry *installed(const Entry *list, uint32_t n) { // the nth, from 1
  for (; list->length; list++)
    if (WORD(list->place) != list->original && !--n) return list;
  return 0;
}

// A sub-menu has its class in front. The class finds the entries; 0 is the way back.
typedef struct Menu Menu;
typedef const void *(*const Class)(const Menu *, uint32_t i);
struct Menu { Class *class; uint32_t length; const char *name; uint16_t type, id; const Entry *list; };
static const void *entry(const Menu *menu, uint32_t i) {
  i &= 0xff;
  return i ? (const void *)installed(menu->list, i) : (const void *)0x100123f8;
}
static Class our_class = entry;
// The number of entries is a part of the menu, so there is one for every number
#define N(name, list, n) {&our_class, sizeof(name) - 1, name, ((n) + 1) << 8 | SUBMENU, 0, list}
#define UP_TO_5(name, list) N(name, list, 0), N(name, list, 1), N(name, list, 2), N(name, list, 3), N(name, list, 4), N(name, list, 5)
static const Menu mod_settings[] = {UP_TO_5("Mod Settings", options)};
#define G(n) N("Mod Guide", pages, n)
static const Menu mod_guide[] = {UP_TO_5("Mod Guide", pages), G(6), G(7), G(8), G(9), G(10), G(11), G(12), G(13)};
_Static_assert(sizeof(mod_settings) / sizeof(Menu) == sizeof(options) / sizeof(Entry), "one for every number");
_Static_assert(sizeof(mod_guide) / sizeof(Menu) == sizeof(pages) / sizeof(Entry), "one for every number");
static const void *full(const Menu *menus) {
  uint32_t n = 0;
  while (installed(menus->list, n + 1)) n++;
  return &menus[n].length;
}

// Utility has eight entries. Misc is always the original one: the light show's settings are here.
static const void *top_entry(const uint32_t *menu, uint32_t i) {
  i &= 0xff;
  if (i == 6) return (const void *)0x081b50d8;
  if (i < 8) return (const void *)menu[4 + i];
  if (!installed(options, 1)) i++; // nothing to set
  return i == 8 ? full(mod_settings) : i == 9 ? full(mod_guide) : 0;
}
USED const void *(*const top_class)(const uint32_t *, uint32_t) = top_entry;

// The settings. Mod 013 looks after its two itself.
// Turning right goes from 3 to 7 filter types, but 7 is the default and stored as 0
USED int32_t get(Params *p, uint32_t id) { (void)p; return (int32_t)setting(id) ^ (id == FILTERS); }
USED void set(Params *p, uint32_t id, int32_t v) { (void)p; set_setting(id, id == FILTERS ? v < 1 : v); }
USED const char *value_text(uint32_t id, uint32_t v) {
  static const char text[3][3][10] = {{"Seq+Tempo", "Sequence", "Tempo"}, {"3", "7"}, {"Off", "On"}};
  return text[id - KEEPS][v < 3 ? v : 0];
}
__asm__(".global get_hook\n.thumb_func\nget_hook:\n  sub.w r3, r1, #0x72\n  cmp r3, #3\n  blo.w get\n  sub.w r0, r0, #0xe90\n"
        "  movw r3, #0xd039\n  movt r3, #0x0815\n  bx r3\n"
        ".global set_hook\n.thumb_func\nset_hook:\n  sub.w r3, r1, #0x72\n  cmp r3, #3\n  blo.w set\n  push {r4, r5, lr}\n"
        "  sub.w r0, r0, #0xe90\n  movw r3, #0x48b3\n  movt r3, #0x0813\n  bx r3\n"
        ".global text_hook\n.thumb_func\ntext_hook:\n  sub.w r3, r1, #0x72\n  cmp r3, #3\n  bhs 1f\n  mov r0, r1\n  mov r1, r2\n"
        "  bl value_text\n  pop {r3, pc}\n1:\n  movw r1, #0x1538\n  movt r1, #0x081b\n  movw r0, #0x2470\n  movt r0, #0x1001\n"
        "  movw r3, #0xa707\n  movt r3, #0x0817\n  bx r3\n");
USED void reset(uint32_t block) { // Reset Settings
  FN(void, 0x0815d124, uint32_t)(block);
  STORED = 0;
}

// Where the menu is: the way from Utility to the open entry
typedef struct { uint32_t c; int8_t marked; uint8_t x5[3]; const void *way[4]; uint8_t depth; } Place;
#define MENU ((Place *)WORD(UI + 0x6a0))

USED void draw_page(uint32_t ui) {
  const Entry *p = MENU->way[MENU->depth - 1];
  FN(void, 0x08179f58, uint32_t, int, int)(ui, 0, 16);
  uint32_t n = 0;
  while (p->text[n]) n++;
  FN(void, 0x0817a234, uint32_t, uint32_t, const char *, int, int)(ui, n, p->text, 1, 0); // each line in the middle
}
USED void turn_page(const Entry *p, int steps) {
  uint32_t n = 1;
  while (installed(pages, n) != p) n++;
  const Entry *next = installed(pages, (steps & 0xff) < 0x80 ? n + 1 : n - 1);
  if (!next || n + (steps & 0xff) == n) return;
  MENU->way[MENU->depth - 1] = next;
  FN(void, 0x0817d97c, uint32_t)(UI); // draws the menu again
}
__asm__(".global draw_hook\n.thumb_func\ndraw_hook:\n  mov r0, r4\n  bl draw_page\n  movw r3, #0x7abf\n  movt r3, #0x0817\n  bx r3\n"
        ".global turn_hook\n.thumb_func\nturn_hook:\n  mov r0, r4\n  mov r1, r6\n  bl turn_page\n  movw r3, #0x6993\n  movt r3, #0x0819\n  bx r3\n");
