SECTIONS { . = 0x94100000; .text : { KEEP(*(.text.a)) *(.text*) *(.rodata*) } /DISCARD/ : { *(.ARM*) *(.comment*) } }
