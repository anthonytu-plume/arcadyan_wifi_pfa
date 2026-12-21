#include <arm32_macros.S>
#include <arm.h>
#include <asm.S>


    .macro read_cpsr reg
    mrs \reg, cpsr
    .endm

   .macro write_cpsr reg
   msr cpsr_fsxc, \reg
   .endm

   .macro invalidate_tlb reg
   /* Invalidate TLB */
   mov \reg, #0
   mcr p15, 0, \reg, c8, c5, 0
   mcr p15, 0, \reg, c8, c6, 0
   mcr p15, 0, \reg, c8, c7, 0
   isb
   dsb
.endm

.global optee_exit_va_eq_pa
.local  optee_smc_entry
.local  save_optee_sysreg

/*
 * Virtually mapped Exit from OPTEE
 *
 */
FUNC optee_exit , :
   nop
   ldr r12,=optee_exit_va_eq_pa
   ldr r12,=0x00100100 /* Point to the identity mapped exit function */
   blx r12
   nop
END_FUNC optee_exit

/*
 * Identity mapped Exit function from OPTEE
 *
 */
.section .identity_map.data, "ax"
.align 8
    optee_exit_va_eq_pa :
    pop {r0-r9}                    /* Pop up 7 + 2 (rfefd sp!) registers */
    read_scr r9
    bic r9, r9, #(SCR_NS)          /* Switch to secure before jumping to ATF */
    write_scr r9
    read_sctlr r9
    bic r9, r9, #(SCTLR_M|SCTLR_C) /* Turn off MMU/Cache before jumping to ATF */
    write_sctlr r9
    bl save_optee_sysreg
    adr r12, optee_smc_entry       /* Pass OPTEE's smc entry point */
    blx r8                         /* Jump to ATF */
    nop

/*
 * Saves all kinds of system register before exiting optee
 */
save_optee_sysreg:
    mrc p15, 0, r11, c0, c0, 5
    and r11, r11, #0xff
    lsl r11, r11, #2
    adr r12, optee_stack
    add r12, r12, r11
    str sp, [r12]
    read_sctlr r13
    bic r13, r13, #(SCTLR_M|SCTLR_C)
    adr r12, optee_sctlr
    add r12, r12, r11
    str r13, [r12]
    read_cpsr r13
    adr r12, optee_cpsr
    add r12, r12, r11
    str r13, [r12]
    read_scr r13
    adr r12, optee_scr
    add r12, r12, r11
    str r13, [r12]
    read_vbar r13
    adr r12, optee_vbar
    add r12, r12, r11
    str r13, [r12]
    read_mair0 r13
    adr r12, optee_mair0
    add r12, r12, r11
    str r13, [r12]
    read_mair1 r13
    adr r12, optee_mair1
    add r12, r12, r11
    str r13, [r12]
    read_dacr r13
    adr r12, optee_dacr
    add r12, r12, r11
    str r13, [r12]
    read_ttbcr r13
    adr r12, optee_ttbcr
    add r12, r12, r11
    str r13, [r12]
    read_mvbar r13
    adr r12, optee_mvbar
    add r12, r12, r11
    str r13, [r12]
    read_ttbr0 r13
    adr r12, optee_ttbr0
    add r12, r12, r11
    str r13, [r12]
    read_ttbr1 r13
    adr r12, optee_ttbr1
    add r12, r12, r11
    str r13, [r12]
    bx lr

/*
 *
 * Restores all kinds of system register before entering optee
 *
 */
restore_optee_sysreg :
    mrc p15, 0, r8, c0, c0, 5
    and r8, r8, #0xff
    lsl r8, r8, #2

    adr r9, optee_sctlr
    add r9, r9, r8
    ldr r11, [r9]
    write_sctlr r11
    adr r9, optee_cpsr
    add r9, r9, r8
    ldr r11, [r9]
    write_cpsr r11
    adr r9, optee_scr
    add r9, r9, r8
    ldr r11, [r9]
    write_scr r11
    adr r9, optee_vbar
    add r9, r9, r8
    ldr r11, [r9]
    write_vbar r11
    adr r9, optee_mair0
    add r9, r9, r8
    ldr r11, [r9]
    write_mair0 r11
    adr r9, optee_mair1
    add r9, r9, r8
    ldr r11, [r9]
    write_mair1 r11
    adr r9, optee_dacr
    add r9, r9, r8
    ldr r11, [r9]
    write_dacr r11
    adr r9, optee_ttbcr
    add r9, r9, r8
    ldr r11, [r9]
    write_ttbcr r11
    adr r9, optee_mvbar
    add r9, r9, r8
    ldr r11, [r9]
    write_mvbar r11
    adr r9, optee_ttbr0
    add r9, r9, r8
    ldr r11, [r9]
    write_ttbr0 r11
    adr r9, optee_ttbr1
    add r9, r9, r8
    ldr r11, [r9]
    write_ttbr1 r11

    invalidate_tlb r11
    bx lr

/*
 * Entry into OPTEE
 *
 */
optee_smc_entry :
    mov r12, r14                /* Save link register */
    cps #CPSR_MODE_MON          /* Switch to monitor mode */
    mrc p15, 0, r8, c0, c0, 5   /* Get stack pointer */
    and r8, r8, #0xff
    lsl r8, r8, #2

    adr r9, optee_stack
    add r9, r9, r8
    ldr sp, [r9]

    bl restore_optee_sysreg           /* Get system regsiters */

    read_sctlr r9
    orr r9, r9, #(SCTLR_M | SCTLR_C)  /* Turn on MMU / Cache before working on OPTEE  */
    write_sctlr r9

    read_scr r9
    orr r9, r9, #(SCR_NS)             /* Switch to non-secure before working on OPTEE */
    write_scr r9
    mov r14, r12                      /* Restore link register */
    ldr r9,=sm_smc_entry
    bx  r9

/*
 * Area to save and restore OPTEE's system register
 */
.balign 8
optee_cpsr:
.word 0x1234
.word 0x1234
.word 0x1234
.word 0x1234
optee_sctlr:
.word 0x1234
.word 0x1234
.word 0x1234
.word 0x1234
optee_stack:
.word 0x1234
.word 0x1234
.word 0x1234
.word 0x1234
optee_scr:
.word 0x1234
.word 0x1234
.word 0x1234
.word 0x1234
optee_vbar:
.word 0x1234
.word 0x1234
.word 0x1234
.word 0x1234
optee_mair0:
.word 0x1234
.word 0x1234
.word 0x1234
.word 0x1234
optee_mair1:
.word 0x1234
.word 0x1234
.word 0x1234
.word 0x1234
optee_dacr:
.word 0x1234
.word 0x1234
.word 0x1234
.word 0x1234
optee_ttbcr:
.word 0x1234
.word 0x1234
.word 0x1234
.word 0x1234
optee_mvbar:
.word 0x1234
.word 0x1234
.word 0x1234
.word 0x1234
optee_ttbr0:
.word 0x1234
.word 0x1234
.word 0x1234
.word 0x1234
optee_ttbr1:
.word 0x1234
.word 0x1234
.word 0x1234
.word 0x1234
