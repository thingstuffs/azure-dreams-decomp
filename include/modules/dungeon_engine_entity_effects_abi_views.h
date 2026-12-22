#ifndef ENTITY_EFFECTS_ABI_VIEWS_H
#define ENTITY_EFFECTS_ABI_VIEWS_H
#include "common.h"
/* The finder of a free slot among 64 returns -1 or 0..63. */
s16 free_entry_short(void) __asm__("func_800A71F4");
#endif
