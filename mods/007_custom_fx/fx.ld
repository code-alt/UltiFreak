/* Appended to the FX image, directly behind its stock end. */
SECTIONS {
  . = 0x0801dee0;
  .text : ALIGN(8) { KEEP(*(.entry)) *(.text*) *(.rodata*) . = ALIGN(32); }
  /DISCARD/ : { *(.ARM.*) *(.comment) *(.note*) }
  .bad : { *(.data*) *(.bss*) *(COMMON) }
  ASSERT(SIZEOF(.bad) == 0, "no RAM sections allowed")
}
