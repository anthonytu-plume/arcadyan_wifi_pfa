/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * __aeabi_uldivmod implementation for ARMv7
 *
 * Prototype:
 *   unsigned long long __aeabi_uldivmod(unsigned long long n, unsigned long long d);
 *
 * Inputs:
 *   r0:r1 - numerator (n)
 *   r2:r3 - denominator (d)
 *
 * Outputs:
 *   r0:r1 - quotient (q)
 *   r2:r3 - remainder (r)
 */

    .syntax unified
/*  .cpu cortex-a9  @ Or generic armv7-a */
    .arm
    .text
    .align 4
    .global __aeabi_uldivmod
    .type __aeabi_uldivmod, %function

__aeabi_uldivmod:
    push    {r4, r5, r6, lr}

    /* Check for division by zero */
    orrs    r12, r2, r3
    beq     .Ldiv_zero

    /* Check if divisor > dividend */
    cmp     r3, r1
    cmpeq   r2, r0
    bhi     .Lret_zero

    /* Save Numerator N in r4:r5 (will become Remainder R) */
    mov     r4, r0
    mov     r5, r1

    /* Init Quotient Q = 0 in r0:r1 */
    mov     r0, #0
    mov     r1, #0

    /* Calculate alignment shift count using CLZ */
    /* clz(D) -> r6 */
    cmp     r3, #0
    clzne   r6, r3
    clzeq   r6, r2
    addeq   r6, r6, #32

    /* clz(N) -> r12 */
    cmp     r5, #0
    clzne   r12, r5
    clzeq   r12, r4
    addeq   r12, r12, #32

    /* Shift count = clz(D) - clz(N) */
    subs    r6, r6, r12
    /* If shift < 0, D > N (already handled, but safety check) */
    blt     .Lret_zero

    /* Align Divisor D (r2:r3) left by r6 bits */
    mov     r12, r6
    and     lr, r12, #32
    cmp     lr, #0
    beq     .Lshift_less_32

    /* Shift >= 32 */
    sub     r12, r12, #32
    mov     r3, r2, lsl r12
    mov     r2, #0
    b       .Lloop_start

.Lshift_less_32:
    cmp     r12, #0
    beq     .Lloop_start

    rsb     lr, r12, #32
    mov     r3, r3, lsl r12
    orr     r3, r3, r2, lsr lr
    mov     r2, r2, lsl r12

.Lloop_start:
    /* Loop (r6 + 1) times */
    /* r6 is loop counter (decremented at bottom) */

.Lloop:
    /* Q <<= 1 (64-bit shift left) */
    adds    r0, r0, r0
    adc     r1, r1, r1

    /* Compare R (r4:r5) with D (r2:r3) */
    cmp     r5, r3
    cmpeq   r4, r2
    bcc     .Lno_sub

    /* R >= D, subtract D from R */
    subs    r4, r4, r2
    sbc     r5, r5, r3

    /* Set LSB of Q */
    orr     r0, r0, #1

.Lno_sub:
    /* D >>= 1 (64-bit shift right) */
    lsrs    r3, r3, #1
    rrx     r2, r2

    subs    r6, r6, #1
    bpl     .Lloop

    /* Remainder is in r4:r5, move to r2:r3 */
    mov     r2, r4
    mov     r3, r5

    pop     {r4, r5, r6, pc}

.Lret_zero:
    /* Return Q=0, R=N */
    mov     r2, r0
    mov     r3, r1
    mov     r0, #0
    mov     r1, #0
    pop     {r4, r5, r6, pc}

.Ldiv_zero:
    /* Division by zero - return 0 or call __aeabi_idiv0 */
    mov     r0, #0
    mov     r1, #0
    mov     r2, #0
    mov     r3, #0
    pop     {r4, r5, r6, pc}

