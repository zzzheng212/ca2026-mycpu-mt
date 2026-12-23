// SPDX-License-Identifier: MIT
// Startup code: set up sp and gp, clear .bss, let the platform back end
// initialize (on a MyCPU with Zicsr it installs the default trap vector),
// call main, then exit with main's return value. _start sits in .text.start,
// which link.ld places at the reset address (0x80000000). This file has no
// platform-dependent code, so it is the same on every platform (VER-06).
//
// On a core with several harts, all of them start here. Only hart 0 does the
// above; the others branch off to _start_secondary and wait for mt_start
// (mt.h). A single-hart program only executes the csrr and a branch that is
// not taken. T1 and T2 have no CSRs and one hart (MYCPU_NO_ZICSR).

#include <mt.h>

    .section .text.start, "ax"
    .globl _start
    .type _start, @function
_start:
#ifndef MYCPU_NO_ZICSR
    .option push
    .option arch, +zicsr
    csrr    t0, mhartid
    .option pop
    bnez    t0, _start_secondary
#endif
    .option push
    .option norelax
    la      gp, __global_pointer$
    .option pop
    la      sp, __stack_top

    // Zero .bss word by word; link.ld aligns both ends to 4 bytes.
    la      t0, __bss_start
    la      t1, __bss_end
1:
    bgeu    t0, t1, 2f
    sw      zero, 0(t0)
    addi    t0, t0, 4
    j       1b
2:
    call    platform_init
    li      a0, 0           // argc
    li      a1, 0           // argv
    call    main
    call    exit            // does not return
3:
    j       3b
    .size _start, . - _start

#ifndef MYCPU_NO_ZICSR
// Harts other than 0, with t0 = mhartid. Registers: s0 the hart ID, t1 an
// address, t2 a value. mstatus.MIE is 0 from reset, so a pending msip ends the
// wfi but takes no trap.
    .type _start_secondary, @function
_start_secondary:
    mv      s0, t0
    .option push
    .option norelax
    la      gp, __global_pointer$
    .option pop

    // Sleep until hart 0 sets the release flag. mt_start raises this hart's
    // msip first and the flag later; msip stays set, so the wfi does not wait
    // again in between, and a hart that gets here late does not sleep at all.
    .option push
    .option arch, +zicsr
    csrsi   mie, 1 << 3     // MSIE
    .option pop
    la      t1, __mt_release
1:
    wfi
    lw      t2, 0(t1)
    beqz    t2, 1b
    fence   rw, rw          // see all that hart 0 wrote before the flag

    // Clear msip only now: hart 0 waits for it.
    slli    t2, s0, 2
    li      t1, MT_MSIP_BASE
    add     t1, t1, t2
    sw      zero, 0(t1)

    // sp = __stack_top - mhartid * MT_STACK_BYTES, without a multiplier
    la      sp, __stack_top
    li      t1, MT_STACK_BYTES
    mv      t2, s0
2:
    sub     sp, sp, t1
    addi    t2, t2, -1
    bnez    t2, 2b

    mv      a0, s0
    call    hart_main
    call    mt_park         // does not return
    .size _start_secondary, . - _start_secondary
#endif
