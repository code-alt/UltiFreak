@ SPDX-License-Identifier: MIT
@ Mod 006, control core (CM4): the LFO Rate encoders go on behind 100, and the
@ display shows those speeds in Hz. fw_* are firmware addresses, see build.py.
@
@ Step k = 1 to 36 behind 100 is stored as 32768 - 4 * k. Stock steps only use
@ 32439 (99) and 32767 (100), so official firmware plays about 100 Hz instead.
@ A value that comes back changed by 1 still means the same step.
.syntax unified
.thumb
.equ STEPS, 36
.equ LAST_TURN, 0x1001dff0       @ time of the last click upwards; build.py keeps the heap away from it
.equ HOLD, 250                   @ ms without a click before 100 lets go

@ r0 = stored value -> r0 = step behind 100, 0 = stock range. Changes r1, flags.
fast_step:
  movw    r1, #0x7fff
  subs    r0, r1, r0
  subs    r1, r0, #2
  cmp     r1, #4 * STEPS - 1
  ite     ls
  addls   r0, #2
  movhi   r0, #0
  lsrs    r0, r0, #2
  bx      lr

@ LFO Rate turned: replaces 0x0818d6e4 for parameters 48 and 55.
@ r0 = synth parameters, r1 = parameter, r2 = clicks (+ or -)
.global rate_turn
rate_turn:
  push    {r3, r4, r5, r6, r7, lr}
  mov     r4, r0
  mov     r5, r1
  mov     r6, r2
  ldr     r3, [r0]
  ldr     r3, [r3, #0xc]         @ get
  blx     r3
  bic     r7, r0, r0, asr #31    @ not below 0
  bl      fast_step
  cbz     r0, 1f
  add     r7, r0, #100
  b       2f
1:
  movs    r3, #101               @ stock: value -> 0 to 100
  muls    r7, r3, r7
  adds    r7, #50
  lsrs    r7, r7, #15
2:                               @ r7 = position now, 0 to 100 + STEPS
  cmp     r6, #0
  ble     4f
  cmp     r7, #100
  bgt     3f
  bl      fw_081238c4             @ milliseconds
  ldr     r3, =LAST_TURN
  ldr     r2, [r3]
  str     r0, [r3]
  subs    r0, r0, r2
  adds    r6, r7
  cmp     r6, #100
  ble     5f
  cmp     r7, #100
  bne     6f                     @ arriving: stop at 100
  cmp     r0, #HOLD
  bls     6f                     @ still turning: stay
  b       5f
3:
  adds    r6, r7
  b       5f
4:
  adds    r6, r7
  cmp     r7, #100
  ble     5f
  cmp     r6, #100
  bge     5f
6:
  movs    r6, #100
5:                               @ r6 = new position
  bic     r6, r6, r6, asr #31
  cmp     r6, #100 + STEPS
  it      gt
  movgt   r6, #100 + STEPS
  subs    r2, r6, #100
  bgt     7f
  rsb     r2, r6, r6, lsl #15    @ stock: position -> value
  adds    r2, #50
  movs    r3, #100
  udiv    r2, r2, r3
  b       8f
7:
  lsls    r2, r2, #2
  rsb     r2, r2, #0x8000
8:
  mov     r0, r4
  mov     r1, r5
  ldr     r3, [r4]
  ldr     r3, [r3, #8]           @ set
  blx     r3
  pop     {r3, r4, r5, r6, r7, pc}

@ Text of a value: from 0x0817abd4 (r1 = parameter, r2 = value) -> r0 = text
.global value_hook
value_hook:
  cmp     r1, #48
  it      ne
  cmpne   r1, #55
  bne     1f
  push    {r1, r2, r3, lr}
  mov     r0, r2
  bl      fast_step
  cbz     r0, 2f
  adr     r3, hertz
  add     r3, r3, r0, lsl #1
  ldrh    r2, [r3, #-2]
  adr     r1, format
  ldr     r0, =0x10012470        @ the stock code's own buffer for numbers
  bl      fw_0812c7b0             @ sprintf
  ldr     r0, =0x10012470
  pop     {r1, r2, r3, pc}
2:
  pop     {r1, r2, r3, lr}
1:
  push    {r3, r4, r5, r6, r7, lr} @ replaced instructions
  cmp     r1, #0xcd
  b.w     fw_0817abd8
.balign 4
.ltorg
format: .asciz "%d Hz"
.balign 4
hertz:
