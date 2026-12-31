@ PROYECTO JOSH, pasos 5a y 5b. Viaje de 32 a 64 bits y regreso. Secuencia de cambio: la misma del preloader original de la K10.
.syntax unified
.arch armv8-a
.arm
.equ GUARDA, 0x94800000
.equ RVBAR,  0x10200038
.equ ENTRA64,0x94410000
.global viaje
viaje:                              @ r0 = pedido; devuelve la respuesta de 64 bits
    push {r4-r11, lr}
    ldr  r1, =GUARDA
    str  r0, [r1, #0x04]
    str  sp, [r1, #0x08]
    mrc  p15, 0, r2, c1, c0, 0      @ SCTLR
    str  r2, [r1, #0x0c]
    mrc  p15, 0, r2, c12, c0, 0     @ VBAR
    str  r2, [r1, #0x10]
    mrc  p15, 0, r2, c1, c0, 2      @ CPACR
    str  r2, [r1, #0x14]
    mrc  p15, 0, r2, c2, c0, 0      @ TTBR0
    str  r2, [r1, #0x18]
    mrc  p15, 0, r2, c2, c0, 2      @ TTBCR
    str  r2, [r1, #0x1c]
    mrc  p15, 0, r2, c3, c0, 0      @ DACR
    str  r2, [r1, #0x20]
    mrc  p15, 0, r2, c9, c12, 0     @ PMCR: la herramienta mide sus pausas con este contador
    str  r2, [r1, #0x24]
    mrc  p15, 0, r2, c9, c12, 1
    str  r2, [r1, #0x28]
    mrc  p15, 0, r2, c9, c13, 0
    str  r2, [r1, #0x2c]
    mrrc p15, 1, r2, r3, c15        @ CPUECTLR
    strd r2, r3, [r1, #0x30]
    mrs  r2, cpsr
    str  r2, [r1, #0x38]
    adr  r2, vuelve
    str  r2, [r1, #0x3c]
    mov  r2, #0
    mcr  p15, 0, r2, c7, c5, 0      @ limpia instrucciones viejas
    dsb  sy
    isb  sy
    ldr  r2, [r1, #0x00]
    cmp  r2, #0
    bne  1f                         @ ya tenemos el nivel alto en 64 bits: basta llamarlo
    ldr  r4, =RVBAR
#ifndef ENSAYO
    ldr  r2, [r4]
    str  r2, [r1, #0x40]
    ldr  r2, =ENTRA64
    str  r2, [r4]
    ldr  r2, [r4]
    dsb  sy
    mrc  p15, 0, r0, c12, c0, 2
    orr  r0, r0, #1
    mcr  p15, 0, r0, c12, c0, 2
    dsb  sy
    isb  sy
    mrc  p15, 0, r0, c12, c0, 2
    orr  r0, r0, #2
    mcr  p15, 0, r0, c12, c0, 2
    dsb  sy
    isb  sy
2:  wfi
    b    2b
#endif
1:  .inst 0xe1600070                @ smc #0
    b    1b
vuelve:
    ldr  r1, =GUARDA
    ldr  sp, [r1, #0x08]
    ldr  r2, [r1, #0x10]
    mcr  p15, 0, r2, c12, c0, 0
    ldr  r2, [r1, #0x14]
    mcr  p15, 0, r2, c1, c0, 2
    ldr  r2, [r1, #0x18]
    mcr  p15, 0, r2, c2, c0, 0
    ldr  r2, [r1, #0x1c]
    mcr  p15, 0, r2, c2, c0, 2
    ldr  r2, [r1, #0x20]
    mcr  p15, 0, r2, c3, c0, 0
    mov  r2, #0
    mcr  p15, 0, r2, c8, c7, 0
    mcr  p15, 0, r2, c7, c5, 0
    dsb  sy
    ldr  r2, [r1, #0x0c]
    mcr  p15, 0, r2, c1, c0, 0
    isb  sy
    ldr  r2, [r1, #0x2c]
    mcr  p15, 0, r2, c9, c13, 0
    ldr  r2, [r1, #0x28]
    mcr  p15, 0, r2, c9, c12, 1
    ldr  r2, [r1, #0x24]
    bic  r2, r2, #6
    mcr  p15, 0, r2, c9, c12, 0
    isb  sy
    ldr  r0, [r1, #0x44]
    pop  {r4-r11, pc}
.ltorg
