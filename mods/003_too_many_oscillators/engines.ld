/* Appended to the CM7 image, directly behind its stock end. */
SECTIONS {
  . = 0x08080d48;
  .text : ALIGN(8) { KEEP(*(.entry)) *(.text*) *(.rodata*) . = ALIGN(4); }
  /DISCARD/ : { *(.ARM.*) *(.comment) *(.note*) }
  .bad : { *(.data*) *(.bss*) *(COMMON) }
  ASSERT(SIZEOF(.bad) == 0, "no RAM sections allowed")
}
