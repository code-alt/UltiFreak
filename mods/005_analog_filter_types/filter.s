@ SPDX-License-Identifier: MIT
@ Mod 005: the filter's Type button reaches all seven analog filter types.
@ Appended to the CM4 image at 0x081bc200. Two places jump here:
@   0x081891d6 (Type button, after reading the type):  b.w filter_step
@   0x08172c3a (filter page, before drawing the curve): b.w filter_curve
.syntax unified
.thumb

@ r3 = type now (0-6), r4 = synth parameter object
.global filter_step
filter_step:
  movw    r1, #0xa7f6            @ settings of the mods, see common/cm4.h
  movt    r1, #0x1000
  ldrh    r1, [r1]
  movs    r2, #7
  lsrs    r1, r1, #9
  cmp     r1, #0x53              @ the mark, and "only the three stock types"
  it      eq
  moveq   r2, #3
  adds    r3, #1
  cmp     r3, r2
  it      hs
  movhs   r3, #0                 @ behind the last one comes LP
  movw    r2, #0x7fff
  mul     r2, r3, r2
  adds    r2, #3
  movs    r1, #6
  udiv    r2, r2, r1             @ value of the type, as stock and MiniFreak V
  mov     r0, r4
  ldr     r3, [r4]
  ldr     r3, [r3, #8]           @ set
  movs    r1, #0x18              @ parameter 24 = Filter Type
  blx     r3
  b.w     fw_081890c6            @ end of the button handler

@ r0 = type, r4 = screen, r6 = cutoff (0-63), r7 = height of the resonance peak.
@ Stock draws types 3 and 6 like a band pass. y: 0x18 = level of the sound,
@ 0x30 = bottom. Notch: flat with a gap. Notch2: flat with the resonance on top.
.global filter_curve
filter_curve:
  cmp     r0, #6
  beq     1f
  cmp     r0, #3
  beq     2f
  cmp     r0, #5                 @ replaced instructions
  bhi     3f
  b.w     fw_08172c3e
3:
  b.w     fw_08172d3a
2:
  movs    r7, #0x30
1:
  movs    r2, #0x18
  movs    r1, #0
  mov     r0, r4
  bl      fw_08179f58            @ start at x, y
  str     r7, [sp]
  add.w   r3, r6, #0x20
  movs    r2, #0x18
  add.w   r1, r6, #0x1f
  mov     r0, r4
  bl      fw_08179f90            @ curve by way of r1, r2 to r3, [sp]
  movs    r2, #0x18
  str     r2, [sp]
  movs    r3, #0x7c
  add.w   r1, r6, #0x21
  mov     r0, r4
  bl      fw_08179f90
  b.w     fw_08172c76
.balign 4
