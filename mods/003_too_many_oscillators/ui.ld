/* Appended to the CM4 image, in the slot behind mod 002. */
fw_08120394 = 0x08120394;
fw_0815c2c4 = 0x0815c2c4;
fw_0815c844 = 0x0815c844;
fw_0815c8aa = 0x0815c8aa;
fw_0815c8ae = 0x0815c8ae;
fw_0815c8cc = 0x0815c8cc;
fw_0815c8d6 = 0x0815c8d6;
fw_0815c8f4 = 0x0815c8f4;
fw_0815c98a = 0x0815c98a;
fw_0815c9f8 = 0x0815c9f8;
fw_0815ca24 = 0x0815ca24;
fw_0815ca48 = 0x0815ca48;
fw_0815ca56 = 0x0815ca56;
fw_0817b866 = 0x0817b866;
fw_0817bd2c = 0x0817bd2c;
fw_0817be3a = 0x0817be3a;
fw_0817bea2 = 0x0817bea2;
fw_0817e0aa = 0x0817e0aa;
fw_0817e0c8 = 0x0817e0c8;
fw_0817e152 = 0x0817e152;
fw_0818e142 = 0x0818e142;
fw_0816697a = 0x0816697a;
fw_0817b89c = 0x0817b89c;
fw_0817b8a2 = 0x0817b8a2;
fw_0817e0a2 = 0x0817e0a2;
fw_0818e006 = 0x0818e006;
fw_0818e01c = 0x0818e01c;
SECTIONS {
  . = 0x081b9d80;
  .text : { *(.text*) . = ALIGN(4); }
  /DISCARD/ : { *(.ARM.*) *(.note*) }
}
