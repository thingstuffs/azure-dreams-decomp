#ifndef SLUS_SPADSTK_H
#define SLUS_SPADSTK_H

/* Scratchpad stack switch: Sony's SetSpadStack and ResetSpadStack sample macros (SPADSTK.H of PsyQ Run-time
 * Library 4.4, July 1997, SPAD_STACK_ADDR 0x1f8003fc), in the form the game adapted: the stack drops by 4
 * bytes instead of the sample's 24, and the reset ends with an explicit no-operation after the reload. The
 * asm volatile statements are genuine source; they keep the function's entry code from moving past the
 * switch. The port build has no scratchpad stack to switch to, so the macros are empty. */
#define SPAD_STACK_ADDR 0x1f8003fc

#ifndef NON_MATCHING
#define SetSpadStack(addr) { \
    __asm__ volatile ("move $8,%0"     ::"r"(addr):"$8","memory"); \
    __asm__ volatile ("sw $29,0($8)"   ::         :"$8","memory"); \
    __asm__ volatile ("addiu $8,$8,-4" ::         :"$8","memory"); \
    __asm__ volatile ("move $29,$8"    ::         :"$8","memory"); \
}

#define ResetSpadStack() { \
    __asm__ volatile ("addiu $29,$29,4" :::"$29","memory"); \
    __asm__ volatile ("lw $29,0($29)"   :::"$29","memory"); \
    __asm__ volatile ("nop"); \
}
#else
#define SetSpadStack(addr) { (void)(addr); }
#define ResetSpadStack() { }
#endif

#endif
