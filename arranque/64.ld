SECTIONS { . = 0x94410000; .text : { KEEP(*(.text.a_entra)) *(.text*) *(.rodata*) *(.data*) *(.bss*) } /DISCARD/ : { *(.comment*) *(.eh_frame*) *(.note*) } }
