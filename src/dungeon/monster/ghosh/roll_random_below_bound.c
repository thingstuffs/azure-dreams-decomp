#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "dungeon/monster/baloon.h"

/* The function called here takes a signed bound and returns its random sample. */

/* Calls random_below_limit with bound and returns its result. */
s32 roll_random_below_bound(s32 bound) {
    return random_below_limit(bound);
}
