/* Appended to the CM4 image, in the slot behind mod 005. */
fw_0815c2c0 = 0x0815c2c0;
fw_0815ca74 = 0x0815ca74;
fw_08135f24 = 0x08135f24;
fw_08139994 = 0x08139994;
fw_08166a32 = 0x08166a32;
fw_081687cc = 0x081687cc;
fw_0817c330 = 0x0817c330;
fw_0817c868 = 0x0817c868;
fw_0818d8f8 = 0x0818d8f8;
SECTIONS {
  . = 0x081bb19c;
  .text : { *(.text*) *(.rodata*) . = ALIGN(4); }
  . = 0x081bc800; /* free, 512 bytes; used when both mods do not fit into the slot */
  .extra : { *(.extra*) . = ALIGN(4); }
  /DISCARD/ : { *(.ARM.*) *(.comment) *(.note*) }
  .bad : { *(.data*) *(.bss*) *(COMMON) }
  ASSERT(SIZEOF(.bad) == 0, "no RAM sections allowed")
}
