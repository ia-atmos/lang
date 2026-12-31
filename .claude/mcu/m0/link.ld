MEMORY { FLASH (rx): ORIGIN = 0, LENGTH = 256K  RAM (rw): ORIGIN = 0x20000000, LENGTH = 16K }
ENTRY(Reset)
SECTIONS {
 .text : { KEEP(*(.vec)) *(.text*) *(.rodata*) . = ALIGN(4); KEEP(*(.init)) KEEP(*(.fini)) } >FLASH
 .ARM.exidx : { *(.ARM.exidx*) *(.ARM.extab*) } >FLASH
 .init_array : { __preinit_array_start = .; __preinit_array_end = .; __init_array_start = .; KEEP(*(.init_array*)) __init_array_end = .; __fini_array_start = .; __fini_array_end = .; . = ALIGN(4); etext = .; } >FLASH
 .data : { sdata = .; *(.data*) . = ALIGN(4); edata = .; } >RAM AT>FLASH
 .bss (NOLOAD) : { sbss = .; *(.bss*) *(COMMON) . = ALIGN(4); ebss = .; end = .; } >RAM
 stack_top = ORIGIN(RAM)+LENGTH(RAM);
}
