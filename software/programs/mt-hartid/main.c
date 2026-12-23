// SPDX-License-Identifier: MIT
// Every hart starts and knows its number: each one stores its mhartid in its
// own word of a shared array and raises its own flag, and hart 0 prints them
// in order. A separate flag says that a word is written, because 0 is a valid
// hart ID. Only hart 0 prints: the harts share one console.
//
// Class multihart. The output depends on HARTS: expected.txt for 1,
// expected-h2.txt and expected-h3.txt for 2 and 3.

#include <mt.h>
#include <stdint.h>
#include <stdio.h>

#ifdef MYCPU_NO_ZICSR

// T1 and T2 have no mhartid.
int main(void)
{
    return 1;
}

#else

static volatile uint32_t ids[MT_MAX_HARTS];
static volatile uint32_t done[MT_MAX_HARTS];

static void report(unsigned h)
{
    uint32_t id;

    __asm__ volatile(
        ".option push\n"
        ".option arch, +zicsr\n"
        "    csrr    %0, mhartid\n"
        ".option pop\n"
        : "=r"(id));
    ids[h] = id;
    __asm__ volatile("fence rw, rw" : : : "memory");  // the word, then its flag
    done[h] = 1;
}

void hart_main(unsigned h)
{
    report(h);
}

int main(void)
{
    mt_start();
    report(0);
    for (unsigned h = 0; h < __harts; h++) {
        while (!done[h])
            ;
        __asm__ volatile("fence rw, rw" : : : "memory");
        printf("hart %u: mhartid %u\n", h, (unsigned) ids[h]);
    }
    return 0;
}

#endif
