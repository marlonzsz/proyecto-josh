// PROYECTO JOSH, paso 5d. Residente en EL3: recibe los nucleos, entrega la tablet a XNU en EL1 no seguro y atiende PSCI.
.equ GUARDA, 0xBFF00000
.section .text.a_entra,"ax"
.global entra
entra:
    msr  daifset, #15
    ic   iallu
    dsb  sy
    isb
    mov  x0, #0x1830
    movk x0, #0x30c5, lsl #16
    msr  sctlr_el3, x0
    isb
    mrs  x0, S3_1_C15_C2_1
    orr  x0, x0, #0x40
    msr  S3_1_C15_C2_1, x0
    isb
#ifdef ENSAYO
    ldr  x0, =62500000
#else
    ldr  x0, =13000000
#endif
    msr  cntfrq_el0, x0
    mrs  x19, mpidr_el1
    and  x19, x19, #0xff
    cbnz x19, otros
    ldr  x1, =GUARDA
    mov  w0, #1
    str  w0, [x1]
#ifndef ENSAYO
    ldr  w0, [x1, #0x40]
    ldr  x2, =0x10200038
    str  w0, [x2]
#endif
comun:                              // pedidos de la PC (32 bits)
    mov  x19, #0
    bl   prepara
    ldr  x1, =GUARDA
    ldr  w0, [x1, #0x04]
    cmp  w0, #0x9000                // despegue: ya no se vuelve
    b.eq despega
    bl   pedido
    b    regresa
otros:
    bl   prepara
    mov  x0, x19
    bl   despierta                  // devuelve en x0 la direccion de los datos: entrada, contexto
    ldp  x1, x0, [x0]
    b    baja
despega:
    bl   prepara_xnu
    ldr  x1, =GUARDA
    ldr  x0, [x1, #0x88]            // boot_args
    ldr  x1, [x1, #0x80]            // entrada
    b    baja
prepara:
    ldr  x0, =0xBFF80000
    sub  x0, x0, x19, lsl #14
    mov  sp, x0
    ldr  x0, =vectores
    msr  vbar_el3, x0
    msr  cptr_el3, xzr
    mov  x0, #0x73                  // el kernel puede tocar los ajustes propios del Cortex-A53
    msr  actlr_el3, x0
    mov  x0, #0x20000
    msr  mdcr_el3, x0
    mov  x0, #0x30
    msr  scr_el3, x0
    isb
    ret
baja:                               // x0 = argumento, x1 = entrada en EL1 no seguro, sin memoria virtual ni caches
    mov  x2, #0x431
    msr  scr_el3, x2
    isb
    mov  x2, #0x80000000
    msr  hcr_el2, x2
    mov  x2, #0x33ff
    msr  cptr_el2, x2
    msr  hstr_el2, xzr
    mov  x2, #0x73
    msr  actlr_el2, x2
    msr  vttbr_el2, xzr
    msr  cntvoff_el2, xzr
    mov  x2, #3
    msr  cnthctl_el2, x2
    mrs  x2, pmcr_el0
    ubfx x2, x2, #11, #5
    msr  mdcr_el2, x2
    mrs  x2, midr_el1
    msr  vpidr_el2, x2
    mrs  x2, mpidr_el1
    msr  vmpidr_el2, x2
    mov  x2, #0x0830
    movk x2, #0x30c5, lsl #16
    msr  sctlr_el2, x2
    mov  x2, #0x0800
    movk x2, #0x30d0, lsl #16
    msr  sctlr_el1, x2
    msr  cntv_ctl_el0, xzr
    msr  cntp_ctl_el0, xzr
    mov  x2, #0x3c5
    msr  spsr_el3, x2
    msr  elr_el3, x1
    tlbi alle1
    ic   iallu
    dsb  sy
    isb
    mov  x1, xzr
    mov  x2, xzr
    mov  x3, xzr
    eret
psci:                               // SMC desde el kernel: conserva x4 en adelante
    sub  sp, sp, #272
    stp  x4, x5, [sp, #0]
    stp  x6, x7, [sp, #16]
    stp  x8, x9, [sp, #32]
    stp  x10, x11, [sp, #48]
    stp  x12, x13, [sp, #64]
    stp  x14, x15, [sp, #80]
    stp  x16, x17, [sp, #96]
    stp  x18, x19, [sp, #112]
    stp  x20, x21, [sp, #128]
    stp  x22, x23, [sp, #144]
    stp  x24, x25, [sp, #160]
    stp  x26, x27, [sp, #176]
    stp  x28, x29, [sp, #192]
    str  x30, [sp, #208]
    bl   atiende
    ldp  x4, x5, [sp, #0]
    ldp  x6, x7, [sp, #16]
    ldp  x8, x9, [sp, #32]
    ldp  x10, x11, [sp, #48]
    ldp  x12, x13, [sp, #64]
    ldp  x14, x15, [sp, #80]
    ldp  x16, x17, [sp, #96]
    ldp  x18, x19, [sp, #112]
    ldp  x20, x21, [sp, #128]
    ldp  x22, x23, [sp, #144]
    ldp  x24, x25, [sp, #160]
    ldp  x26, x27, [sp, #176]
    ldp  x28, x29, [sp, #192]
    ldr  x30, [sp, #208]
    add  sp, sp, #272
    eret
regresa:
    ldr  x1, =GUARDA
    str  w0, [x1, #0x44]
    ldr  w0, [x1, #0x0c]
    and  w0, w0, #0xfffffffe
    and  w0, w0, #0xfffffffb
    msr  sctlr_el1, x0
    mov  x0, #0x1d3
    msr  spsr_el3, x0
    ldr  w0, [x1, #0x3c]
    msr  elr_el3, x0
    tlbi alle1
    dsb  sy
    isb
    eret
falla:
    mrs  x2, esr_el3
    mrs  x3, elr_el3
    mrs  x4, far_el3
    ldr  x1, =GUARDA
    stp  x0, x2, [x1, #0x50]
    stp  x3, x4, [x1, #0x60]
    dsb  sy
    lsr  w2, w2, #26
    ldr  w3, [x1, #0x48]
    cbnz w3, 1f                     // XNU ya manda: no hay a donde volver
    mov  w0, #0xdead0000
    orr  w0, w0, w2
    b    regresa
1:
    mrs  x1, esr_el3
    mrs  x2, elr_el3
    mrs  x3, far_el3
    bl   informe
2:  wfi
    b    2b
.balign 2048
vectores:
.set n, 0
.rept 16
.balign 128
.if n == 12
    mrs  x1, esr_el3
    lsr  w1, w1, #26
    cmp  w1, #0x13
    b.eq comun
.endif
.if n == 8
    str  x30, [sp, #-16]!
    mrs  x30, esr_el3
    lsr  w30, w30, #26
    cmp  w30, #0x17
    ldr  x30, [sp], #16
    b.eq psci
.endif
    mov  x0, #n
    b    falla
.set n, n+1
.endr
