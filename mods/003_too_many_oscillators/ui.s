@ SPDX-License-Identifier: MIT
@ Too many oscillators, control core (CM4) part: longer Type lists, knob names, values and
@ pop-ups for the added engines. Appended at 0x081b9d80. fw_* are fixed firmware addresses, see
@ ui.ld. build.py puts the constants in front and the tables behind.
@
@ Constants: NOSC added oscillators, NFX added effects.
@ List position, osc 1: 0-23 stock, 24-LAST1 added oscillators.
@ List position, osc 2: 0-20 stock, FX effects, SMP osc 1's nine sample engines,
@ ADD-LAST2 the first added oscillators again.
@ Engine number: added oscillators in list order, then effects.
@
@ The firmware knows 24 / 30 types; a value v means type (v * 24 + 11) >> 15 or
@ (v * 30 + 14) >> 15. The added engines share the bands of stock types: osc 1
@ types 11-13, osc 2 types 20 and 27-29. The place inside the band tells them
@ apart. Everything not patched here sees the stock type.
.thumb
.text

@ r0 = v * 24 + 11  ->  r0 = list position of osc 1. Changes only r0 and flags.
.global list_pos1
list_pos1:
  push    {r1, r2, lr}
  ubfx    r1, r0, #11, #4        @ place inside the band, sixteenths
  ubfx    r0, r0, #15, #16       @ type
  subs    r2, r0, #11
  cmp     r2, #2
  bhi     1f                     @ also below 11
  add.w   r2, r1, r2, lsl #4
  ldr     r1, =place1
  ldrb    r0, [r1, r2]
1:
  pop     {r1, r2, pc}

@ r0 = v * 30 + 14  ->  r0 = list position of osc 2. Changes only r0 and flags.
.global list_pos
list_pos:
  push    {r1, r2, lr}
  ubfx    r1, r0, #11, #4
  ubfx    r0, r0, #15, #16
  cmp     r0, #20
  blo     1f
  subs    r2, r0, #26
  ble     2f
  cmp     r2, #3
  bhi     1f
3:
  add.w   r2, r1, r2, lsl #4
  ldr     r1, =place2
  ldrb    r0, [r1, r2]
1:
  pop     {r1, r2, pc}
2:
  mov     r2, #0
  cmp     r0, #20
  beq     3b
  adds    r0, #SMP - 21
  pop     {r1, r2, pc}

@ --- Parameter from MiniFreak V: from 0x08166974 (r0 -> {number, value}).
@ After a save the plugin sends the types back, rounded to the ones it knows.
@ Such a value would turn an added engine into the stock type of its band.
.global host_hook
host_hook:
  ldrh    r1, [r0]
  ldrsh.w r2, [r0, #2]
  cmp     r1, #3
  beq     1f
  cmp     r1, #13
  beq     1f
2:
  ldr     r3, =0x081ad7fc        @ replaced instructions
  b.w     fw_0816697a
1:
  push    {r3, r4, r5, r6, r7, lr}
  mov     r4, r0
  cmp     r1, #3
  ite     eq
  moveq   r5, #24
  movne   r5, #30
  mov     r6, r2
  ldr     r0, =0x081ad7fc
  ldr     r0, [r0]
  ldr     r3, [r0]
  ldr     r3, [r3, #0xc]         @ get
  blx     r3
  cmp     r0, r6
  beq     3f                     @ no change
  lsrs    r7, r5, #1
  subs    r7, #1                 @ rounding, 14 or 11
  mla     r0, r0, r5, r7
  mla     r1, r6, r5, r7
  asrs    r0, r0, #15            @ type now
  asrs    r1, r1, #15            @ type sent
  cmp     r0, r1
  bne     3f
  movw    r2, #0x7fff
  mla     r1, r1, r2, r7
  subs    r5, #1
  udiv    r1, r1, r5             @ the one value the plugin uses for it
  subs    r1, r1, r6
  adds    r1, #3
  cmp     r1, #6
  bhi     3f
  pop     {r3, r4, r5, r6, r7, pc} @ ignore
3:
  mov     r0, r4
  ldrsh.w r2, [r0, #2]
  pop     {r3, r4, r5, r6, r7, lr}
  b       2b

@ r0 = list position of osc 2 now. Changes r1-r3, r12.
osc2_pos:
  push    {r4, lr}
  ldr     r0, =0x081ad7fc
  ldr     r0, [r0]               @ synth parameters
  ldr     r3, [r0]
  ldr     r3, [r3, #0xc]         @ get
  movs    r1, #13                @ Type 2
  blx     r3
  movs    r2, #30
  muls    r0, r2, r0
  adds    r0, #14
  bl      list_pos
  pop     {r4, pc}

@ --- Type encoder, osc 1: from 0x0818dffe (r5 = new list position, may be out
@ of range, r4 = parameters)
.global encoder1_hook
encoder1_hook:
  cmp     r5, #24
  bge     1f
  mov     r3, r5
  b.w     fw_0818e006             @ stock path
1:
  cmp     r5, #LAST1
  it      gt
  movgt   r5, #LAST1
  ldr     r3, =values1
  subs    r5, #24
  ldrh.w  r2, [r3, r5, lsl #1]
  b.w     fw_0818e01c             @ set parameter 3 to r2

@ r3 = v * 24 + 11  ->  r3 = list position of osc 1. Changes only r3 and flags.
.global list_pos1_r3
list_pos1_r3:
  push    {r0, lr}
  mov     r0, r3
  bl      list_pos1
  mov     r3, r0
  pop     {r0, pc}

@ --- Type encoder, osc 2: from 0x0818dc44 (r3 = v * 30 + 14, r6 = steps
@ turned, r4 = parameters)
.global encoder_hook
encoder_hook:
  mov     r0, r3
  bl      list_pos
  adds    r6, r0, r6
  it      mi
  movmi   r6, #0
  cmp     r6, #LAST2
  it      gt
  movgt   r6, #LAST2
  ldr     r3, =values2
  cmp     r6, #SMP + 6           @ types 27-29 and added engines
  bhs     1f
  cmp     r6, #SMP
  bhs     3f
  subs    r2, r6, #FX
  bhs     2f
  mov     r2, r6
  b       4f
3:
  sub     r2, r6, #SMP - 21      @ type 21-26
4:
  movw    r3, #0x7fff            @ stock formula
  mul     r2, r2, r3
  adds    r2, #14
  movs    r3, #29
  udiv    r2, r2, r3
  b.w     fw_0818e142             @ set parameter 13 to r2
1:
  sub     r2, r6, #SMP + 6 - NFX @ behind the effects
2:
  ldrh.w  r2, [r3, r2, lsl #1]
  b.w     fw_0818e142

@ --- knob names, osc 1: from 0x0817be9e (r3 = v * 24 + 11, r4 = param 4-6)
.global label1_hook
label1_hook:
  bl      list_pos1_r3
  cmp     r3, #24
  bhs     1f
  b.w     fw_0817bea2             @ stock path
1:
  subs    r3, #24                @ engine
  subs    r4, #4                 @ knob
label:
  add.w   r3, r3, r3, lsl #1
  add     r3, r4
  ldr     r0, =labels
  ldrb    r3, [r0, r3]
  ldr     r0, =text
  add.w   r0, r0, r3, lsl #2
  pop     {r4, r5, r6, pc}       @ return from the stock function

@ --- knob names, osc 2: from 0x0817be32 (r3 = v * 30 + 14, r4 = param 14-16,
@ r0 is kept for the stock code)
.global label_hook
label_hook:
  bl      list_pos_r3
  cmp     r3, #FX
  bhs     1f
  orr     r3, r3, #0x2000
  b.w     fw_0817be3a             @ stock path
1:
  cmp     r3, #SMP
  blo     2f
  cmp     r3, #ADD
  bhs     3f
  subs    r3, #SMP - 15          @ matching osc 1 type
  subs    r4, #10                @ matching osc 1 param (4-6)
  b.w     fw_0817bea2             @ osc 1 path
2:
  adds    r3, #ADD - FX + NOSC
3:
  subs    r3, #ADD               @ engine
  subs    r4, #14                @ knob
  b       label

list_pos_r3:                     @ same for osc 2
  push    {r0, lr}
  mov     r0, r3
  bl      list_pos
  mov     r3, r0
  pop     {r0, pc}

@ --- knob values, osc 1: from 0x0817b898 (r3 = v * 24 + 11, r5 = param 4-6,
@ r6 = page object)
.global value1_hook
value1_hook:
  bl      list_pos1_r3
  cmp     r3, #24
  bhs     1f
  b.w     fw_0817b89c             @ stock path
1:
  subs    r3, #24                @ engine
  subs    r2, r5, #5             @ knob - 1
  b       value

@ --- knob values, osc 2: from 0x0817b85a (r3 = v * 30 + 14, r5 = param 14-16,
@ r6 = page object)
.global value_hook
value_hook:
  bl      list_pos_r3
  sub.w   r2, r5, #15
  cmp     r3, #FX
  bhs     1f
  orr     r4, r3, #0x2000
  b.w     fw_0817b866             @ stock path
1:
  cmp     r3, #SMP
  blo     4f
  cmp     r3, #ADD
  bhs     3f
  subs    r3, #SMP - 15          @ format like the osc 1 type, r5 stays osc 2
  orr     r4, r3, #0x1000
  cmp     r5, #14
  beq     2f
  b.w     fw_0817b866
2:
  b.w     fw_0817bd2c             @ osc 1 path for the first knob (reads param r5)
3:
  subs    r3, #ADD               @ engine
  b       value
4:
  subs    r3, #FX - NOSC         @ effect
value:                           @ r3 = engine, r2 = knob - 1
  add.w   r3, r3, r3, lsl #1
  add     r3, r2
  adds    r3, #1                 @ engine * 3 + knob
  ldr     r1, =lists
1:
  ldrb    r0, [r1], #4
  cmp     r0, #0xff
  beq     plain
  cmp     r0, r3
  bne     1b
  sub     r4, r1, #4             @ knob with named settings
  ldr.w   r0, [r6, #0x668]
  ldr     r3, [r0]
  ldr     r3, [r3, #0xc]
  mov     r1, r5
  blx     r3
  bic     r0, r0, r0, asr #31    @ not below 0
  ldrb    r1, [r4, #1]           @ number of settings
  muls    r0, r1, r0
  lsrs    r0, r0, #15
  ldrb    r1, [r4, #2]           @ first one
  add     r0, r1
  ldr     r1, =choices
  ldrb    r1, [r1, r0]
  ldr     r0, =text
  add.w   r0, r0, r1, lsl #2
  add     sp, #0xc               @ return from the stock function
  pop     {r4, r5, r6, r7, pc}
plain:                           @ 0-100, like VAnalog
  cmp     r5, #14
  blo     1f
  movw    r4, #0x2004
  b.w     fw_0817b866
1:
  movw    r4, #0x1004            @ osc 1
  b.w     fw_0817b8a2

@ --- Knob memory. The firmware remembers three knobs per stock type, so engines
@ sharing a band would overwrite each other's. Each added one gets its own place:
@ slots = 3 values per engine, osc 1 from position 24, then osc 2 from FX,
@ then the two list positions. The RAM is taken from the start of the heap.
.equ POS1, NSLOTS * 6
.equ POS2, NSLOTS * 6 + 1

@ Start-up and before every preset: from 0x0815c2c0 (r0 = value memory)
.global reset_hook
reset_hook:
  ldr     r1, =starts
  ldr     r2, =SLOTS
  movs    r3, #NSLOTS * 6
1:
  subs    r3, #2
  ldrh.w  r12, [r1, r3]
  strh.w  r12, [r2, r3]
  bne     1b
  movs    r3, #23                @ the types the firmware begins with
  strb.w  r3, [r2, #POS1]
  movs    r3, #20
  strb.w  r3, [r2, #POS2]
  push.w  {r4, r5, r6, r7, r8, r9, r10, r11, lr} @ replaced instruction
  b.w     fw_0815c2c4

@ Knob turned, osc 1: from 0x0815c8f0 (r0 = value memory, r3 = param 4-6,
@ r5 -> {number, value})
.global knob1_hook
knob1_hook:
  ldr     r1, =SLOTS
  ldrb.w  r2, [r1, #POS1]
  subs    r2, #24
  bhs     1f
  ldrh.w  r2, [r0, #0x90]        @ replaced instruction
  b.w     fw_0815c8f4
1:
  subs    r3, #4
save:                            @ r2 = slot, r3 = knob
  add.w   r2, r2, r2, lsl #1
  add     r3, r2
  ldrh    r2, [r5, #2]
  strh.w  r2, [r1, r3, lsl #1]
  b.w     fw_0815c8cc            @ return from the stock function

@ Same for osc 2: from 0x0815c8d2 (r3 = param 14-16)
.global knob2_hook
knob2_hook:
  ldr     r1, =SLOTS
  ldrb.w  r2, [r1, #POS2]
  cmp     r2, #FX
  bhs     1f
  ldrh.w  r2, [r0, #0x146]       @ replaced instruction
  b.w     fw_0815c8d6
1:
  subs    r2, #FX - NOSC
  subs    r3, #14
  b       save

@ Type set, osc 1: from 0x0815c982 (r4 = value memory, r5 -> {number, value},
@ r6 -> busy flag)
.global type1_hook
type1_hook:
  ldrsh.w r0, [r5, #2]
  bic     r0, r0, r0, asr #31    @ not below 0
  movs    r3, #24
  muls    r0, r3, r0
  adds    r0, #11
  bl      list_pos1
  ldr     r3, =SLOTS
  strb.w  r0, [r3, #POS1]
  ldrb.w  r3, [r4, #0x328]       @ a preset is loading: it brings its own knobs
  cbnz    r3, 2f
  subs    r1, r0, #24
  bhs     1f
  mov     r0, r4
  b.w     fw_0815c98a             @ stock path
1:
  mov     r0, r1
  movs    r1, #4
  bl      recall
  b.w     fw_0815c9f8
2:
  b.w     fw_0815c8cc

@ Same for osc 2: from 0x0815c836 (r2 = 1 for effects, 0 for oscillators)
.global type2_hook
type2_hook:
  strh.w  r2, [r4, #0x326]       @ which Volume to use
  ldrsh.w r0, [r5, #2]
  bic     r0, r0, r0, asr #31
  movs    r3, #30
  muls    r0, r3, r0
  adds    r0, #14
  bl      list_pos
  ldr     r3, =SLOTS
  strb.w  r0, [r3, #POS2]
  ldrb.w  r8, [r4, #0x328]
  cmp.w   r8, #0
  bne     2b
  cmp     r0, #FX
  bhs     1f
  b.w     fw_0815c844             @ stock path
1:
  subs    r0, #FX - NOSC
  movs    r1, #14
  bl      recall
  ldr     r5, =0x081ad7fc
  ldr     r5, [r5]
  b.w     fw_0815c8aa

@ r0 = slot, r1 = first param, r6 -> busy flag. Sets the three knobs the way the
@ stock code does. Returns r7 as that code needs it.
recall:
  push.w  {r3, r4, r5, r8, r9, lr}
  add.w   r0, r0, r0, lsl #1
  ldr     r4, =SLOTS
  add.w   r4, r4, r0, lsl #1
  mov     r5, r1
  ldr     r7, =0x10001100
  ldr     r2, [r7]
  orr     r2, r2, #8
  str     r2, [r7]
  movs    r2, #1
  strb    r2, [r6]
  ldr     r3, =0x081ad7fc
  ldr.w   r8, [r3]               @ synth parameters
  mov.w   r9, #3
1:
  ldrsh   r2, [r4], #2
  mov     r1, r5
  mov     r0, r8
  ldr.w   r3, [r8]
  ldr     r3, [r3, #8]           @ set
  blx     r3
  adds    r5, #1
  subs.w  r9, r9, #1
  bne     1b
  pop.w   {r3, r4, r5, r8, r9, pc}

@ --- osc 1 type changed: from 0x0815ca1a (r3 = osc 1 type, r4 = value memory)
.global osc1_load_hook
osc1_load_hook:
  cmp     r3, #15
  beq     2f
  subs    r3, #16
  cmp     r3, #7
  bls     3f
  bl      osc2_kind              @ osc 1 needs no data: look at osc 2
  cmp     r0, #1
  beq     2f
  bhi     3f
  b.w     fw_0815ca48             @ nothing to load
2:
  b.w     fw_0815ca56             @ load the remembered wavetable
3:
  b.w     fw_0815ca24             @ load the remembered sample

@ --- osc 2 type changed: from 0x0815c8aa (r4 = value memory)
.global osc2_load_hook
osc2_load_hook:
  ldrh.w  r3, [r4, #0x90]        @ osc 1 type
  cmp     r3, #15
  bhs     1f                     @ osc 1 owns the buffer
  bl      osc2_kind
  cmp     r0, #1
  blo     1f
  ite     eq
  addweq  r9, r4, #0x329         @ remembered wavetable name
  addwne  r9, r4, #0x33b         @ remembered sample name
  mov     r0, r9
  bl      fw_08120394             @ strlen
  str     r0, [sp]               @ {length, text}, the caller's own scratch slots
  str.w   r9, [sp, #4]
  ldr     r3, =0x081ad820
  ldr     r0, [r3]               @ object that holds the loaded file name
  ldr     r3, [r0]
  ldr.w   r12, [r3, #8]
  movs    r1, #2
  ldrd    r2, r3, [sp]
  blx     r12
1:
  ldrh.w  r0, [r4, #0x326]       @ replaced instruction
  b.w     fw_0815c8ae

@ What does osc 2 play? r4 = value memory. r0 = 0 nothing, 1 wavetable,
@ 2 sample. The remembered type decides; only types 27-29 need the exact value.
osc2_kind:
  push    {r3, lr}
  ldrh.w  r0, [r4, #0x146]       @ osc 2 type
  cmp     r0, #21
  blo     kind
  adds    r0, #SMP - 21
  cmp     r0, #SMP + 6
  blo     kind
  bl      osc2_pos
kind:                            @ list position -> kind
  cmp     r0, #SMP
  beq     1f
  blo     3f
  cmp     r0, #ADD
  bhs     3f
  movs    r0, #2
  pop     {r3, pc}
1:
  movs    r0, #1
  pop     {r3, pc}
3:
  movs    r0, #0
  pop     {r3, pc}

@ --- "is a wavetable / sample engine active?" (menu entries, select pages)
.global is_wavetable
is_wavetable:                    @ replaces 0x08188094
  push    {r3, lr}
  bl      active_kind
  cmp     r0, #1
  b       1f
.global is_sample
is_sample:                       @ replaces 0x081880d0
  push    {r3, lr}
  bl      active_kind
  cmp     r0, #2
1:
  ite     eq
  moveq   r0, #1
  movne   r0, #0
  pop     {r3, pc}

active_kind:                     @ 0 = none, 1 = wavetable, 2 = sample/granular
  push    {r3, lr}
  ldr     r0, =0x081ad7fc
  ldr     r0, [r0]               @ synth parameters
  ldr     r3, [r0]
  ldr     r3, [r3, #0xc]         @ get
  movs    r1, #3                 @ Type 1
  blx     r3
  movs    r2, #24
  muls    r0, r2, r0
  adds    r0, #11
  asrs    r0, r0, #15
  cmp     r0, #15
  beq     1f
  bgt     2f
  bl      osc2_pos
  b       kind
1:
  movs    r0, #1
  pop     {r3, pc}
2:
  movs    r0, #2
  pop     {r3, pc}

@ --- Type pop-up, osc 1: from 0x0817e14a (r3 = v * 24 + 11)
.global popup1_hook
popup1_hook:
  bl      list_pos1_r3
  cmp     r3, #24
  bhs     1f
  b.w     fw_0817e152             @ stock path: icon and name
1:
  subs    r3, #24                @ engine
  cmp     r3, #LAST1 - 24
  bhi     2f
  ldr     r1, =names1 + 24 * 4
  ldr.w   r6, [r1, r3, lsl #2]
  ldr     r1, =icons
  ldrb    r5, [r1, r3]
  b.w     fw_0817e0c8             @ draw icon r5 and name r6
2:
  b.w     fw_0817e0a2             @ draw nothing

@ --- Type pop-up, osc 2: from 0x0817e0a6 (r0 = list position)
.global popup_hook
popup_hook:
  cmp     r0, #FX
  bhs     1f
  b.w     fw_0817e0aa             @ stock path
1:
  ldr     r1, =names2
  ldr.w   r6, [r1, r0, lsl #2]
  ldr     r1, =icons
  cmp     r0, #SMP
  blo     2f
  subs    r0, #ADD               @ engine
  bhs     3f
  add     r3, r0, #ADD - SMP + 15 @ matching osc 1 type
  b.w     fw_0817e152
2:
  subs    r0, #FX - NOSC         @ engine
3:
  ldrb    r5, [r1, r0]
  b.w     fw_0817e0c8
.balign 4
.ltorg

