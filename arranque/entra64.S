// PROYECTO JOSH, paso 5b. Mini arranque: recibe a los 4 nucleos en EL3 y los baja a EL1 no seguro con memoria virtual y caches.
.equ GUARDA, 0x94800000
.equ NUC,    0x94801000             // estado de cada nucleo: +0x100*n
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
    mrs  x0, S3_1_C15_C2_1          // CPUECTLR.SMPEN: coherencia entre nucleos, antes de cualquier cache
    orr  x0, x0, #0x40
    msr  S3_1_C15_C2_1, x0
    isb
    ldr  x0, =13000000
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
comun:                              // nucleo 0: cada pedido de la PC entra por aqui
    mov  x19, #0
    bl   prepara
    ldr  x1, =GUARDA
    ldr  w0, [x1, #0x04]
    tbnz w0, #15, 1f                // pedidos 0x8000: se atienden en EL1
    bl   principal
    b    regresa
1:  mov  w1, w0
    mov  x0, #0
    b    baja
otros:                              // nucleos 1 a 3
    bl   prepara
    ldr  x1, =NUC
    add  x1, x1, x19, lsl #8
    mov  w0, #1
    str  w0, [x1]
    mov  x0, x19
    mov  w1, #0x8000
    b    baja
prepara:
    ldr  x0, =0x94900000
    sub  x0, x0, x19, lsl #14
    mov  sp, x0
    ldr  x0, =vectores
    msr  vbar_el3, x0
    msr  cptr_el3, xzr
    mov  x0, #0x20000
    msr  mdcr_el3, x0
    mov  x0, #0x30
    msr  scr_el3, x0
    isb
    ret
baja:                               // x0 = nucleo, w1 = pedido
    mov  x2, #0x431                 // no seguro, 64 bits
    msr  scr_el3, x2
    isb
    mov  x2, #0x80000000
    msr  hcr_el2, x2
    mov  x2, #0x33ff
    msr  cptr_el2, x2
    msr  hstr_el2, xzr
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
    mov  x2, #0x3c5
    msr  spsr_el3, x2
    ldr  x2, =entra1
    msr  elr_el3, x2
    isb
    eret
entra1:                             // ya en EL1: el nivel donde corre un kernel
    ldr  x2, =vectores1
    msr  vbar_el1, x2
    msr  cpacr_el1, xzr
    ldr  x2, =0xff4400              // 0 = registros, 1 = RAM sin cache, 2 = RAM con cache
    msr  mair_el1, x2
    ldr  x2, =0x803520              // 4 GB, paginas de 4 KB, tablas con cache compartida
    msr  tcr_el1, x2
    ldr  x2, =0x94700000
    msr  ttbr0_el1, x2
    isb
    tlbi vmalle1
    ic   iallu
    dsb  sy
    isb
    mrs  x2, sctlr_el1
    mov  x3, #0x1005
    orr  x2, x2, x3
    msr  sctlr_el1, x2
    isb
    ldr  x2, =0x94650000
    sub  x2, x2, x0, lsl #16
    mov  sp, x2
    mov  x20, x0
    bl   kernelito
    mov  x21, x0
    bl   sin_cache
    mov  x0, x21
    smc  #1
    b    .
sin_cache:                          // apaga la cache de datos y vacia la L1 (32 KB, 128 x 4); no usa la pila
    dsb  sy
    mrs  x2, sctlr_el1
    bic  x2, x2, #4
    msr  sctlr_el1, x2
    isb
    mov  x3, #0
1:  mov  x4, #0
2:  lsl  x5, x3, #6
    orr  x5, x5, x4, lsl #30
    dc   cisw, x5
    add  x4, x4, #1
    cmp  x4, #4
    b.ne 2b
    add  x3, x3, #1
    cmp  x3, #128
    b.ne 1b
    dsb  sy
    mrs  x2, sctlr_el1
    bic  x2, x2, #1
    msr  sctlr_el1, x2
    isb
    ret
duerme:                             // nucleos 1 a 3 al terminar: salen de la coherencia y esperan que la PC les corte la energia
    clrex
    mrs  x0, S3_1_C15_C2_1
    bic  x0, x0, #0x40
    msr  S3_1_C15_C2_1, x0
    isb
    dsb  sy
    ldr  x1, =NUC
    add  x1, x1, x19, lsl #8
    mov  w0, #9
    str  w0, [x1]
    dsb  sy
1:  wfi
    b    1b
regresa:                            // nucleo 0: de vuelta a 32 bits con la herramienta de la PC
    ldr  x1, =GUARDA
    str  w0, [x1, #0x44]
    mov  x0, #0x30
    msr  scr_el3, x0
    isb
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
sube:                               // llamada desde 64 bits: x0 = respuesta
    mrs  x19, mpidr_el1
    and  x19, x19, #0xff
    mrs  x2, esr_el3
    and  x2, x2, #0xffff
    cmp  x2, #2
    b.eq falla1
    cbz  x19, regresa
    b    duerme
falla1:                             // error en EL1
    mov  x0, #0x100
    mrs  x2, esr_el1
    mrs  x3, elr_el1
    mrs  x4, far_el1
    b    anota
falla:                              // error en EL3, x0 = vector
    mrs  x2, esr_el3
    mrs  x3, elr_el3
    mrs  x4, far_el3
anota:
    mrs  x19, mpidr_el1
    and  x19, x19, #0xff
    ldr  x1, =NUC
    add  x1, x1, x19, lsl #8
    str  x0, [x1, #0x40]
    str  x2, [x1, #0x48]
    str  x3, [x1, #0x50]
    str  x4, [x1, #0x58]
    dsb  sy
    lsr  w2, w2, #26
    mov  w0, #0xdead0000
    orr  w0, w0, w2
    cbz  x19, regresa
    str  w0, [x1]
1:  wfi
    b    1b
.balign 2048
vectores:
.set n, 0
.rept 16
.balign 128
.if n == 12 || n == 8
    mrs  x1, esr_el3
    lsr  w1, w1, #26
.if n == 12
    cmp  w1, #0x13
    b.eq comun
.else
    cmp  w1, #0x17
    b.eq sube
.endif
.endif
    mov  x0, #n
    b    falla
.set n, n+1
.endr
.balign 2048
vectores1:
.rept 16
.balign 128
    bl   sin_cache
    smc  #2
.endr
