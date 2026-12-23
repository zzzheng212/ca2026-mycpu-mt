// SPDX-License-Identifier: MIT
// Counting, releasing and parking the harts of a multithreaded MyCPU (mt.h).
// The other half is the path of harts other than 0 in crt0.S.
//
// It is linked into every program, but only a multi-hart program calls
// mt_start: rv32emu has no CLINT, and T1 and T2 have no CSRs either.

#include <mmio.h>
#include <mt.h>

_Static_assert(MT_MSIP_BASE == CLINT_BASE + CLINT_MSIP,
               "mt.h and mmio.h disagree on the address of msip");

unsigned __harts = 1;

// Set to 1 to release the harts that wait in crt0.S. It must be in .data: the
// compiler would put a zero into .bss, which holds arbitrary words until hart 0
// has cleared it, and a hart may read the flag before that.
__attribute__((section(".data"))) volatile uint32_t __mt_release = 0;

#ifdef MYCPU_NO_ZICSR

void mt_start(void) {}

void mt_park(void)
{
    for (;;)
        ;
}

#else

static uint32_t msip_of(unsigned h)
{
    return CLINT_BASE + CLINT_MSIP + (4 * h);
}

void mt_start(void)
{
    // The CLINT keeps a 1 only in the msip of a hart that exists; any other
    // offset reads 0. The harts found here wake up, see that the flag is still
    // 0 and wait on with their msip set, so none of them can miss the release.
    unsigned n = 1;
    while (n < MT_MAX_HARTS) {
        mmio_write32(msip_of(n), 1);
        if (mmio_read32(msip_of(n)) == 0)
            break;
        n++;
    }
    __harts = n;

    // What hart 0 has written so far is visible before the flag is.
    __asm__ volatile("fence rw, rw" : : : "memory");
    __mt_release = 1;

    // A hart clears its msip once it has seen the flag. An msip that the
    // program sent before that would be lost, so wait for all of them.
    for (unsigned h = 1; h < n; h++) {
        while (mmio_read32(msip_of(h)) != 0)
            ;
    }
}

void mt_park(void)
{
    // mie = 0: no interrupt that is pending can end the wfi over and over.
    __asm__ volatile(
        ".option push\n"
        ".option arch, +zicsr\n"
        "    csrw    mie, zero\n"
        ".option pop\n");
    for (;;)
        __asm__ volatile("wfi");
}

#endif

__attribute__((weak)) void hart_main(unsigned h)
{
    (void) h;
    mt_park();
}
