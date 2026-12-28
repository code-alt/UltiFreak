@ SPDX-License-Identifier: MIT
@ Mod 006, audio core (CM7): LFO speeds above 100 Hz.
@
@ The LFO objects get their rate as a number from 0 to 65532 in steps of 4. A
@ fast one is marked with bit 0: (x << 2) | 1, where x counts from 100 Hz
@ upwards, UNIT per semitone. One UNIT is one click of the stock range, so
@ modulation of the rate goes smoothly through 100 Hz.
.syntax unified
.thumb
.equ STEPS, 36
.equ UNIT, 164

@ Per voice and LFO: from 0x0803f0f6 and 0x0803f1ec (r9 = rate with modulation,
@ r5 + r0 = LFO object). Returns r9 ready to store. Free: r10, r11.
.macro rate base, back
  add     r5, r0                 @ replaced instruction
  ldr     r10, =\base            @ rate without modulation, half of the CM4's value
  ldrsh.w r10, [r10]
  rsb     r11, r10, #0x3fc0
  add     r11, #0x3e             @ 0x3ffe - rate: 2 * (step - 1)
  cmp     r11, #2 * STEPS - 1
  bhi     1f
  sub     r9, r9, r10            @ modulation
  lsr     r11, r11, #1
  add     r11, r11, #1           @ step 1 to 36
  mov     r10, #UNIT
  mla     r9, r11, r10, r9
  cmp     r9, #0
  ble     2f
  mov     r10, #UNIT * STEPS
  cmp     r9, r10
  it      gt
  movgt   r9, r10
  lsl     r9, r9, #2
  orr     r9, r9, #1
  b.w     \back
2:
  add     r9, r9, #0x3fc0        @ modulated down into the stock range
  add     r9, r9, #0x3f
1:
  usat    r9, #14, r9            @ stock
  lsl     r9, r9, #2
  b.w     \back
.endm

.global lfo1_rate
lfo1_rate:
  rate    0x2001aa94, fw_0803f100
.global lfo2_rate
lfo2_rate:
  rate    0x2001aaa2, fw_0803f1f6

@ Number -> Hz: from 0x0801afae (r4 = LFO object)
.global rate_to_hz
rate_to_hz:
  ldrh    r2, [r4, #4]           @ replaced instructions
  ldr     r3, [r4, #0x28]
  lsls    r0, r2, #31
  bne     1f
  b.w     fw_0801afb2
1:
  lsrs    r2, r2, #2
  movs    r3, #UNIT
  udiv    r0, r2, r3             @ semitone
  mls     r2, r0, r3, r2         @ and the rest
  adr     r3, hertz
  add     r3, r3, r0, lsl #2
  vldr    s15, [r3]
  vldr    s13, [r3, #4]
  vsub.f32 s13, s13, s15
  vmov    s14, r2
  vcvt.f32.u32 s14, s14
  vmul.f32 s13, s13, s14
  vldr    s14, per_unit
  vfma.f32 s15, s13, s14
  vldr    s14, [r4, #0x50]       @ what the stock code has ready here
  ldrb.w  r2, [r4, #0x44]
  b.w     fw_0801afe2
.balign 4
per_unit: .float 0.006097561      @ 1 / UNIT
.ltorg
hertz:
