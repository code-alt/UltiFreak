// SPDX-License-Identifier: MIT
// Custom FX, control core (CM4) part: a longer Type list, names, knob labels, values
// and remembered knobs for the added effects. FW_* are fixed firmware addresses.
//
// The firmware knows 13 types; a value v means type (v * 13 + 6) >> 15. The added
// effects share Bit Crusher's band, the place inside the band tells them apart.
// Everything not patched here sees Bit Crusher.
//
// Compiled three times, see build.py: the effects alone (SLOT4 0), the fourth slot alone
// (N 0, mod 007) and both.
//
// "Position": 0-12 the stock type, 13 and up the added effects.
#include "../007_fourth_fx_slot/slot4.h"
#include <stdint.h>
#include "tables_ui.h" // N, SLOT4, HOST, LIMIT, LIGHTEST, loads[], place[], values[], starts[], labels[], shows[], order[]; see build.py

typedef struct Params Params;
typedef struct { void *a, *b; void (*set)(Params *, uint32_t, int32_t); int32_t (*get)(Params *, uint32_t); } ParamsClass;
struct Params { const ParamsClass *c; };
#define FX_PARAMS ((Params *)FW_WORD(0x081ad82c))
#define PANEL_PARAMS ((Params *)FW_WORD(0x081ad7f8)) // 5: the FX slot being edited
#define FW_WORD(a) (*(uint32_t *)(a))
#define FW_NUMBER ((int (*)(char *, uint8_t *, int32_t))0x0817a531u) // writes a number with one decimal
#define FW_TEXT ((char *)0x100124acu)          // buffer the firmware uses for it
#define FW_RESTORING (*(volatile uint8_t *)0x100122d2u)
#define FW_FLAGS (*(volatile uint32_t *)0x10001100u)
#define UI 0x10010834u
#define FW_POPUP ((void (*)(uint32_t, const char *, int))0x0817dfe5u)
#define STR2(x) #x
#define STR(x) STR2(x)
#define USED __attribute__((used))
#if N && SLOT4
#define EXTRA __attribute__((section(".extra"), noinline)) // see ui.ld
#else
#define EXTRA
#endif

typedef struct {
  int16_t knob[3][N][3];   // slots 1-3: the added effects
  int16_t four[13 + N][4]; // slot 4: every type by position; time, intensity, amount, sub-type
  uint8_t now[3];
  uint8_t shown;   // the panel shows slot 4 (and the firmware believes it is slot 3)
  uint8_t keep;    // the next slot selection is ours
  uint8_t writing; // slot 4 is being written by us
} Memory;
#define MEM ((Memory *)0x1001deb0u) // kept free by heap_end
_Static_assert(sizeof(Memory) <= 0x140, "too big");
_Static_assert(__builtin_offsetof(Memory, shown) == SHOWN_OFFSET, "see tables_ui.h");

static uint32_t position(int32_t v) {
  uint32_t r = (uint32_t)(v * 13 + 6), t = r >> 15 & 0xffff;
  if (t == HOST && place[r >> 11 & 15]) t = 12u + place[r >> 11 & 15];
  return t;
}
static int32_t raw(uint32_t id) { return FX_PARAMS->c->get(FX_PARAMS, id); }
static void set_raw(uint32_t id, int32_t v) { FX_PARAMS->c->set(FX_PARAMS, id, v); }
static uint32_t slot_position(uint32_t slot) { return position(raw(slot * 9 + 1)); }
static int32_t type_value(uint32_t p) { return p > 12 ? values[p - 13] : (int32_t)((p * 32767u + 6u) / 12u); }
static uint32_t panel_slot(int32_t v) { return (uint32_t)(v * 3 + 1) >> 15; }

#if !SLOT4
#define WINDOW FX_PARAMS
static int32_t window_get(Params *w, uint32_t id) { return w->c->get(w, id); }
static void window_set(Params *w, uint32_t id, int32_t v) { w->c->set(w, id, v); }
#else
// ---- the fourth slot
//
// Stored in six values of the preset that the firmware saves and sends but never uses;
// see slot4.h. All screens, knobs and buttons reach the FX settings through one object.
// They get "window" instead: while slot 4 is shown, it swaps slot 3's numbers (18 to 23)
// for those of slot 4. So the firmware's own code for slot 3 serves slot 4 as well.
static const uint8_t home[6] = {6, 7, 15, 16, 24, 25}; // on, type, time, intensity, amount, sub-type
static int home_of(uint32_t id) {
  for (int i = 0; i < 6; i++)
    if (home[i] == id) return i;
  return -1;
}
static int four_valid(void) { return (uint32_t)raw(6) >> 4 == SIGN && (uint32_t)raw(7) >> 8 == SIGN_TYPE; }
static uint32_t four_position(void) {
  if (!four_valid()) return 0;
  uint32_t t = (uint32_t)raw(7) >> 3 & 31;
  if (t > 15) t = place[t - 16] ? 12u + place[t - 16] : 0;
  return t > 12 + N ? 0 : t;
}
static int32_t four_get(uint32_t k) {
  int ok = four_valid();
  if (k == 0) return ok && raw(6) & 8 ? 32767 : 0;
  if (k == 1) return type_value(four_position());
  return k > 5 ? 0 : ok ? raw(home[k]) : MEM->four[0][k - 2];
}
static void four_type(uint32_t p) { // with the knobs it had
  uint32_t t = p;
  if (p > 12)
    for (t = 16; place[t - 16 & 15] != p - 12; t++) {}
  set_raw(7, (int32_t)(SIGN_TYPE << 8 | t << 3 | 4));
  FW_FLAGS |= 8;
  FW_RESTORING = 1;
  for (uint32_t i = 0; i < 4; i++) set_raw(home[i + 2], MEM->four[p][i]);
  FW_RESTORING = 0;
  FW_FLAGS &= ~8u;
}
// More than the FX chip can calculate with slot 4 on? p = the type for this slot. The chip
// calculates slots 1 to 3 even when they are off. Slot 4 costs nothing while it is off, and
// three effects alone always fit.
EXTRA static int heavy(uint32_t p, uint32_t slot) {
  uint32_t n = loads[p];
  for (uint32_t s = 0; s < 4; s++)
    if (s != slot) n += loads[s == 3 ? four_position() : slot_position(s)];
  return n > LIMIT;
}
// Slot 4 is about to be switched on
static int refuse(void) {
  if (four_get(0) || !heavy(four_position(), 3)) return 0;
  FW_POPUP(UI, " FX chip: \nat its limit", 1);
  return 1;
}
static void four_set(uint32_t k, int32_t v) {
  if (k > 5) return;
  if (!k && v > 16383 && refuse()) return;
  MEM->writing = 1;
  if (!four_valid()) set_raw(6, SIGN << 4 | 4), four_type(0);
  if (k == 0) set_raw(6, (int32_t)(SIGN << 4 | (uint32_t)(v > 16383) << 3 | 4));
  else if (k == 1) four_type(position(v));
  else set_raw(home[k], v);
  MEM->writing = 0;
}

// Numbers from 64: slot 3 even while slot 4 is shown
static int32_t window_get(Params *w, uint32_t id) {
  (void)w;
  if (id > 63) return raw(id - 64);
  return MEM->shown && id - 18 < 9 ? four_get(id - 18) : raw(id);
}
static void window_set(Params *w, uint32_t id, int32_t v) {
  (void)w;
  if (MEM->shown && id - 18 < 9) four_set(id - 18, v);
  else set_raw(id, v);
}
static const ParamsClass window_class = {0, 0, window_set, window_get};
extern void slot_button(Params *, uint32_t);
// Behind the class: what the mods in ../common/cm4.h know as FourthSlot
static const struct { Params p; const uint8_t *shown; void (*next)(Params *, uint32_t); int (*refuse)(void); } window = {{&window_class}, &MEM->shown, slot_button, refuse};
USED const Params *const window_pointer = &window.p;
#define WINDOW ((Params *)&window)

// All three slot lights mean slot 4.
static void lights(void) {
  if (!MEM->shown) return;
  typedef struct { void (**c)(void *, uint32_t, uint32_t); } Lights;
  Lights *o = *(Lights **)FW_WORD(0x081ad830);
  uint32_t dark = FW_WORD(0x10012344), lit = FW_WORD(0x10012348);
  for (uint32_t i = 0; i < 3; i++) o->c[0](o, 0x6c + i, lit);
  o->c[0](o, 0x6f, four_get(0) ? lit : dark);
}
#endif

// v * 13 + 6 -> position, in place of "ubfx rX, rX, #15, #16". Changes only rX and flags.
#define POSITION(R, A, B) __asm__( \
  ".global pos_" R "\n.thumb_func\npos_" R ":\n" \
  "  push {" A ", " B ", lr}\n  ubfx " A ", " R ", #11, #4\n  ubfx " R ", " R ", #15, #16\n  cmp " R ", #" STR(HOST) "\n  bne 1f\n" \
  "  ldr " B ", =place\n  ldrb " A ", [" B ", " A "]\n  cbz " A ", 1f\n  add.w " R ", " A ", #12\n1:\n  pop {" A ", " B ", pc}\n.ltorg\n");
POSITION("r0", "r1", "r2")
POSITION("r3", "r1", "r2")
POSITION("r5", "r1", "r2")

// Heap limit, in place of "ldr r4, =size; subs r2, r2, r4": 336 bytes less, for MEM (0x140) and mod 005 (0x10)
__asm__(".global heap_end\n.thumb_func\nheap_end:\n  ldr r4, =0x081226b0\n  ldr r4, [r4]\n  add.w r4, r4, #0x150\n  subs r2, r2, r4\n  bx lr\n.ltorg\n");

// Entries that run C code first. A result other than 0 means: done.
#define OR_STOCK(NAME, C, STOCK) __asm__( \
  ".global " NAME "\n.thumb_func\n" NAME ":\n  push {r0, r1, r2, r3, r4, lr}\n  bl " C "\n  cbz r0, 1f\n" \
  "  add sp, #20\n  pop {pc}\n1:\n  pop {r0, r1, r2, r3, r4, lr}\n" STOCK);
#if N
OR_STOCK("label_hook", "label_text", "  cmp r1, #14\n  push {r3, r4, r5, lr}\n  b.w fw_0817c330\n")
OR_STOCK("value_hook", "value_text", "  push.w {r4, r5, r6, r7, r8, r9, lr}\n  b.w fw_0817c868\n")
#endif
OR_STOCK("listen_hook", "listen", "  push.w {r3, r4, r5, r6, r7, r8, r9, lr}\n  b.w fw_0815ca74\n")
#if N
OR_STOCK("host_hook", "from_plugin", "  ldr r3, =0x081ad82c\n  ldrsh.w r2, [r0, #2]\n  b.w fw_08166a32\n.ltorg\n")
#endif

// Start-up and before every preset, behind the stock reset
__asm__(".global start_hook\n.thumb_func\nstart_hook:\n  push {r0, lr}\n  bl start\n  pop {r0, lr}\n  b.w reset_hook\n");
__asm__(".global reset_hook\n.thumb_func\nreset_hook:\n  push {r0, r1, r2, r3, r4, lr}\n  bl fw_0815c2c0\n  ldr r0, [sp]\n  bl reset\n  pop {r0, r1, r2, r3, r4, pc}\n");
// Type encoder: from 0x0818dd18, r4 = event
__asm__(".global encoder_hook\n.thumb_func\nencoder_hook:\n  ldrsh.w r0, [r4, #2]\n  bl turn_type\n  b.w fw_0818d8f8\n");

USED void start(void) { MEM->shown = MEM->keep = MEM->writing = 0; }
USED void reset(const uint8_t *obj) { // obj = the firmware's knob memory
#if SLOT4
  FW_WORD(UI + 0x66c) = (uint32_t)&window;
  for (uint32_t t = 0; t < 13 + N; t++)
    for (uint32_t k = 0; k < 4; k++) // slot 4 begins like slot 3
      MEM->four[t][k] = t < 13 ? ((const int16_t *)(obj + 0x284))[t * 6 + k] : k < 3 ? starts[t - 13][k] : 0;
#endif
  (void)obj;
  for (int s = 0; s < 3; s++) {
    for (int e = 0; e < N; e++)
      for (int k = 0; k < 3; k++) MEM->knob[s][e][k] = starts[e][k];
    MEM->now[s] = 0;
  }
}

// One FX parameter has changed (obj = the firmware's knob memory).
USED int listen(uint8_t *obj, const int16_t *msg) {
  uint32_t id = (uint16_t)msg[0], s = id / 9, k = id % 9;
  if (FW_RESTORING || id > 25) return 0;
#if SLOT4
  int h = home_of(id);
  if (h >= 0) {
    if (h > 1 && four_valid()) MEM->four[four_position()][h - 2] = msg[1];
    return 1;
  }
#endif
  uint32_t now = MEM->now[s];
  if (k == 1) {
    uint32_t p = position(msg[1]);
    now = MEM->now[s] = p > 12 && p <= 12 + N ? (uint8_t)(p - 12) : 0;
    if (!now) return 0;
    if (obj[0x328]) return 1; // a preset is being loaded, its knobs follow
    Params *f = FX_PARAMS;
    const int16_t *m = MEM->knob[s][now - 1];
    FW_FLAGS |= 8;
    FW_RESTORING = 1;
    for (uint32_t i = 0; i < 3; i++) f->c->set(f, id + 1 + i, m[i]);
    FW_RESTORING = 0;
    FW_FLAGS &= ~8u;
    return 1;
  }
  if (!now || k < 2 || k > 7) return 0;
  if (k < 5) MEM->knob[s][now - 1][k - 2] = msg[1];
  return 1; // not Bit Crusher's knobs
}

// Slots besides this one that use the effect. The vocoders are one unit.
EXTRA static uint32_t users(uint32_t p, uint32_t slot) {
  uint32_t n = 0;
  for (uint32_t s = 0; s < 3 + SLOT4; s++) {
#if SLOT4
    if (s == slot || (s == 3 && !four_valid())) continue;
    uint32_t o = s == 3 ? four_position() : slot_position(s);
#else
    if (s == slot) continue;
    uint32_t o = slot_position(s);
#endif
    n += o == p || ((p == 11 || p == 12) && (o == 11 || o == 12));
  }
  return n;
}
// Some stock effects exist only once and the firmware offers them to one slot at a time;
// the others exist three times. The vocoders make no sense behind the other slots.
EXTRA static int taken(uint32_t p, uint32_t now, uint32_t slot) {
#if SLOT4
  if (four_get(0)) {
    if (loads[p] > loads[now] && heavy(p, slot)) return 1; // a lighter one than now is always fine
  } else if (slot == 3 && heavy(p, 3) && !heavy(LIGHTEST, 3)) return 1; // if nothing fits: all of them, see refuse()
#endif
  if (p > 12) return 0;
  if (slot == 3 && p > 10) return 1;
  if (p > 10 && now > 10 && now < 13) return 0; // from one vocoder to the other
  return users(p, slot) >= (p == 3 || p == 4 || p == 9 || p > 10 ? 1u : 3u);
}

USED void turn_type(int delta) {
  uint32_t slot = panel_slot(PANEL_PARAMS->c->get(PANEL_PARAMS, 5));
  if (slot > 2 || !delta) return;
  uint32_t old = position(window_get(WINDOW, slot * 9 + 1)), me = MEM->shown && slot == 2 ? 3 : slot;
  int i = 0, last = 12 + N;
  while (i < last && order[i] != old) i++;
  int from = i;
  do { // like the firmware: the whole step again if that one is taken
    i += delta;
    if (i < 0 || i > last) { // if the end is taken: the nearest free one
      i = i < 0 ? 0 : last;
      while (i != from && taken(order[i], old, me)) i += i < from ? 1 : -1;
      break;
    }
  } while (taken(order[i], old, me));
  window_set(WINDOW, slot * 9 + 1, type_value(order[i]));
}

#if SLOT4
// The slot button: 1, 2, 3, 4, 1 ...
#define FW_NEXT ((void (*)(Params *, uint32_t))0x08188e69u)
USED void slot_button(Params *panel, uint32_t id) {
  if (MEM->shown) panel->c->set(panel, id, 0);
  else if (panel_slot(panel->c->get(panel, id)) != 2) FW_NEXT(panel, id);
  else MEM->keep = 1, panel->c->set(panel, id, 32767);
}

// Any other selection of a slot leaves slot 4.
extern void panel_stock(void *, uint32_t, int32_t), changed_stock(void *, const int16_t *);
USED void panel_set(void *o, uint32_t id, int32_t v) {
  if (id == 5) {
    if (panel_slot(v) != 2) MEM->shown = 0;
    else if (MEM->keep) MEM->shown = 1;
    MEM->keep = 0;
  }
  panel_stock(o, id, v);
  if (id == 5) lights();
}
__asm__(".global panel_stock\n.thumb_func\npanel_stock:\n  push.w {r4, r5, r6, r7, r8, lr}\n  b.w fw_08139994\n");

// An FX setting has changed: lights, pop-ups, screen
USED void changed(void *o, const int16_t *msg) {
  uint32_t id = (uint16_t)msg[0];
  int h = home_of(id);
  if (h >= 0) {
    if (!MEM->shown) return;
    int16_t m[2] = {(int16_t)(18 + h), (int16_t)four_get((uint32_t)h)};
    changed_stock(o, m);
  } else if (MEM->shown && id - 18 < 9) { // slot 3, from outside
    MEM->shown = 0;
    changed_stock(o, msg);
    MEM->shown = 1;
  } else {
    changed_stock(o, msg);
    if (id > 17) return;
  }
  lights();
}
__asm__(".global changed_stock\n.thumb_func\nchanged_stock:\n  push.w {r4, r5, r6, r7, r8, r9, r10, lr}\n  b.w fw_081687cc\n");

// Setting an FX value. A type change in slots 1 to 3 also writes the unused values, and so
// do Utility > Preset Operations (swap, paste and erase FX: 0x081705c0-0x081717ff).
USED int stray(uint32_t id, uint32_t from) {
  return ((FW_RESTORING && !MEM->writing) || from - 0x081705c0 < 0x1240) && home_of(id) >= 0;
}
__asm__(".global set_hook\n.thumb_func\nset_hook:\n  push {r0, r1, r2, lr}\n  mov r0, r1\n  mov r1, lr\n  bl stray\n  mov r3, r0\n  pop.w {r0, r1, r2, lr}\n"
        "  cbz r3, 1f\n  bx lr\n1:\n  push {r4, r5, r6, r7, lr}\n  sub sp, #12\n  b.w fw_08135f24\n");

// The slot's number on the screens: 3 or 4. Each keeps all registers but the one it sets
// and one that is free there.
#define SHOWN(R) "  ldr " R ", =0x1001deb0 + " STR(SHOWN_OFFSET) "\n  ldrb " R ", [" R "]\n"
__asm__(".global page_4\n.thumb_func\npage_4:\n" SHOWN("r2") "  ldr r3, =0x33205846\n  add.w r3, r3, r2, lsl #24\n  str r3, [sp, #16]\n  bx lr\n"
        ".global digit_r3\n.thumb_func\ndigit_r3:\n" SHOWN("r2") "  add.w r3, r2, #0x33\n  strb.w r3, [sp, #28]\n  bx lr\n"
        ".global digit_r2\n.thumb_func\ndigit_r2:\n" SHOWN("r1") "  add.w r2, r1, #0x33\n  strb.w r2, [sp, #28]\n  bx lr\n"
        ".global redraw_4\n.thumb_func\nredraw_4:\n" SHOWN("r5") "  adds r7, r5, #3\n  movs r5, #19\n  bx lr\n"
        // Assigning modulation, in place of "orr r1, r6, #0x2000": 20, 21, 22 -> 15, 16, 24. r2 is free.
        ".global target_4\n.thumb_func\ntarget_4:\n" SHOWN("r2") "  mov r1, r6\n  cbz r2, 1f\n  cmp r1, #20\n  blo 1f\n  subs r1, #5\n"
        "  cmp r1, #17\n  it eq\n  moveq r1, #24\n1:\n  orr r1, r1, #0x2000\n  bx lr\n"
        // Preset Operations move modulation along with the effects and would take slot 4's numbers for
        // those of other slots. In place of "asrs r2, r3, #12; cmp r2, #2" (is it an FX value?)
        ".global kind_4\n.thumb_func\nkind_4:\n  sub.w r2, r3, #0x2000\n  cmp r2, #15\n  it ne\n  cmpne r2, #16\n  it ne\n  cmpne r2, #24\n"
        "  it ne\n  asrne r2, r3, #12\n  cmp r2, #2\n  bx lr\n"
        // Local Control Off: slot 4 has no MIDI CC numbers. An unknown number sends none.
        ".global assign_4\n.thumb_func\nassign_4:\n" SHOWN("r0") "  cbz r0, 1f\n  cmp r4, #18\n  it hs\n  movhs r4, #0xff\n1:\n  ldr r3, =0x081ad814\n  ldr r0, [r3]\n  bx lr\n.ltorg\n");
USED const char *const target_names[] = {"Time 4", "Intensity 4", "Amount 4"};
#endif

#if N
// Added effect (0 and up) that knob k of parameter id belongs to, or -1
static int effect_of(uint32_t id, uint32_t *k) {
  if (id > 22) return -1;
  *k = id % 9 - 2;
  if (*k > 1) return -1;
  uint32_t p = position(window_get(WINDOW, id / 9 * 9 + 1));
  return p > 12 && p <= 12 + N ? (int)p - 13 : -1;
}

USED const char *label_text(void *ui, uint32_t id) {
  (void)ui;
  uint32_t k;
  int e = effect_of(id, &k);
  return e < 0 ? 0 : labels[e][k];
}

static char *text(char *t, const char *s) {
  while ((*t = *s++)) t++;
  return t;
}
static char *whole(char *t, uint32_t n) {
  if (n >= 10) t = whole(t, n / 10);
  *t++ = (char)('0' + n % 10);
  *t = 0;
  return t;
}
// 2^(x / 4096), x >= 0, times m; error below 0.3 %
static uint32_t power(uint32_t x, uint32_t m) {
  uint32_t f = x & 4095, g = 4096 + (f * (2690 + (((997 * f >> 12) + 409 * (f * f >> 12) / 4096))) >> 12);
  return (uint32_t)(((uint64_t)m * g << (x >> 12)) >> 12);
}

USED const char *value_text(void *ui, uint32_t id) {
  (void)ui;
  uint32_t k;
  int e = effect_of(id, &k);
  if (e < 0) return 0;
  uint32_t v = (uint32_t)window_get(WINDOW, id);
  if (v > 32767) v = 0;
  char *t = FW_TEXT;
  uint8_t pos = 0;
  uint32_t n, show = shows[e][k];
  if (show == PERCENT) {
    FW_NUMBER(t, &pos, (int32_t)((v * 1001 + 500) >> 15));
  } else {
    if (show == TIME && v > 32112) return "Hold";
    // 1/1000 Hz or s at knob 0, and octaves of the whole knob times 125
    static const uint16_t from[] = {0, 100, 397, 550, 40, 25, 700}, range[] = {0, 1000, 633, 366, 526, 423, 416};
    n = power(v * range[show] / 1000, from[show]);
    if (n < 1000) { // 0.25
      n = (n + 5) / 10;
      t = text(t, n < 10 ? "0.0" : n < 100 ? "0." : "1.0");
      if (n < 100) t = whole(t, n);
    } else {
      n = (n + 50) / 100;
      t = whole(t, n / 10);
      *t++ = '.';
      t = whole(t, n % 10);
    }
    text(t, show == HERTZ || show == SPEED ? " Hz" : " s");
  }
  return FW_TEXT;
}

// After a save MiniFreak V sends the type back, rounded to those it knows. That would
// turn an added effect into Bit Crusher.
USED int from_plugin(const int16_t *msg) {
  uint32_t id = (uint16_t)msg[0];
  if (id != 1 && id != 10 && id != 19) return 0;
  if (slot_position(id / 9) < 13 || position(msg[1]) != HOST) return 0;
  uint32_t d = (uint32_t)(msg[1] - (HOST * 32767 + 6) / 12 + 3);
  return d <= 6;
}
#endif
