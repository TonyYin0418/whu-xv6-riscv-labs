OUTPUT_ARCH( "riscv" )
ENTRY( main )

SECTIONS
{
  . = 0x0;
  .text : {
    *(.text .text.*)
    . = ALIGN(16);
    *(.srodata .srodata.* .rodata .rodata.*)
  }
  ASSERT(SIZEOF(.text) <= 0x1000, "initcode: code must fit in page 0")

  /* 内核为全局数据预留两页并清零，只从 ELF 提取第 0 页。 */
  . = 0x1000;
  .data : {
    *(.sdata .sdata.* .data .data.*)
  }
  ASSERT(SIZEOF(.data) == 0, "initcode: writable data must be zero-initialized")
  .bss : {
    *(.sbss .sbss.* .bss .bss.*)
    *(COMMON)
  }
  ASSERT(. <= 0x3000, "initcode: bss must fit in pages 1 and 2")
}
