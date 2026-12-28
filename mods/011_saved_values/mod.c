// SPDX-License-Identifier: MIT
// A turned knob shows "= 51.4" when it is back at the value stored in the preset.
#include "cm4.h"

#define COUNT 252    // synth values 0-223, FX values 0-27, as they lie in a preset
#define TOLERANCE 96 // 0.3 of 100: about the smallest step of a knob

// Behind the messages "loaded" and "saved"
USED void announce(uint32_t o, const PresetMessage *m, void *x) {
  FW_ANNOUNCE(o, m, x);
  MEM->saved_id = m->id;
  MEM->known = 1;
  const int16_t *p = (const int16_t *)(PRESET_NOW + 0x80);
  for (uint32_t i = 0; i < COUNT; i++) MEM->saved[i] = p[i];
  for (uint32_t i = 0; i < 8; i++) MEM->touched[i] = 0;
}

// A snapshot is back. If it belongs to another preset, its stored values are not known here.
USED void restored(uint32_t o, const PresetMessage *m, void *x) {
  FW_ANNOUNCE(o, m, x);
  MEM->known = m->id == MEM->saved_id;
}

typedef struct { uint32_t length; const char *text; } Text;
// The value below a knob is being drawn. Changes the text if it is the stored one.
USED void mark(Text *t, uint32_t from) {
  static const uint8_t home[6] = {6, 7, 15, 16, 24, 25}; // slot 4, see mod 007
  int fx = from - 0x0817379d < 0x4f8;                    // drawn by the FX page
  uint32_t id = *(volatile uint16_t *)(UI + (fx ? 0x6b2 : 0x6b0));
  if (!setting(SAVED) || !MEM->known || id >= (fx ? 28u : 224u)) return;
  if (fx) {
    const FourthSlot *four = fourth();
    if (four && *four->shown && id > 17) {
      if (id > 23) return;
      id = home[id - 18];
    }
    id += 224;
  }
  int32_t d = ((const int16_t *)(PRESET_NOW + 0x80))[id] - MEM->saved[id];
  uint32_t bit = 1u << (id & 31), *touched = &MEM->touched[id >> 5];
  if (d > TOLERANCE || d < -TOLERANCE) {
    *touched |= bit;
  } else if (*touched & bit && t->length && t->length < sizeof MEM->text - 3) {
    char *c = MEM->text;
    *c++ = '=';
    *c++ = ' ';
    for (uint32_t i = 0; i < t->length; i++) *c++ = t->text[i];
    *c = 0;
    t->text = MEM->text;
    t->length += 2;
  }
}
// r0 = screen, r1 = length, r2 = text
__asm__(".global value_hook\n.thumb_func\nvalue_hook:\n  push {r0, r1, r2, lr}\n  add r0, sp, #4\n  mov r1, lr\n  bl mark\n  pop.w {r0, r1, r2, lr}\n"
        "  push {r4, lr}\n  ldr r3, =0x10012404\n  ldr r4, =0x0817a339\n  bx r4\n.ltorg\n");
