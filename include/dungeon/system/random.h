#ifndef DUNGEON_SYSTEM_RANDOM_H
#define DUNGEON_SYSTEM_RANDOM_H

#include "common.h"

extern s32 generate_random_value(void);

/* Samples a random value below the limit, yielding zero for nonpositive limits. */
s32 rand_below_clamped_limit(s32 limit);

#endif
