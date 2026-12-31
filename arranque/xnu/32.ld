SECTIONS { . = 0xBFE00000; .text : { *(.text*) } /DISCARD/ : { *(.ARM*) *(.comment*) } }
