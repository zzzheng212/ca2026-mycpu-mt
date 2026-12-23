// SPDX-License-Identifier: MIT
// Starting the harts of a multithreaded MyCPU (T4 with HARTS > 1).
//
// Every hart begins at _start (runtime/crt0.S). Hart 0 runs main as on a
// single-hart core. The others sleep until main calls mt_start, and then each
// calls hart_main on a stack of its own. A program that never calls mt_start
// leaves them asleep.
//
// crt0.S includes this file too, for the constants.

#pragma once

// The 64 KiB that link.ld reserves for the stack hold one stack per hart: hart
// h starts at __stack_top - h * MT_STACK_BYTES. In a program that calls
// mt_start, hart 0 is limited to MT_STACK_BYTES as well.
#define MT_STACK_BYTES 0x4000
#define MT_MAX_HARTS 4

// msip of hart 0; hart h's is 4 * h bytes above it (the SiFive layout).
#define MT_MSIP_BASE 0x02000000

#ifndef __ASSEMBLER__

// The number of harts: 1 until mt_start has counted them.
extern unsigned __harts;

// Hart 0 calls this once, from main: count the harts, store the count in
// __harts and release the others. When it returns, every other hart has
// cleared the msip that woke it, so msip is free for the program to use.
void mt_start(void);

// Sleep forever. A hart without work ends here.
void mt_park(void) __attribute__((noreturn));

// What hart h (not 0) runs after its release; it parks when this returns. The
// runtime's own version is weak and only parks, so a program that defines
// hart_main replaces it for every hart.
void hart_main(unsigned h);

#endif
