SECTIONS {
  .vectors 0x0 : { *(.vectors) }
  .text 0x100 : { *(.text*) }
  .rodata : { *(.rodata*) }
  .data 0x20000000 : { *(.data*) }
  .bss (ADDR(.data) + SIZEOF(.data)) (NOLOAD) : { *(.bss*) *(COMMON) }
  /DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) *(.eh_frame*) }
}
