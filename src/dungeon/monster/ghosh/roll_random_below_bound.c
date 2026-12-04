#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "dungeon/monster/baloon.h"

/* The local callee consumes a signed bound in a0 and returns its sample in v0.
 * See docs/evidence/r121_hardholds.md for its complete body and placement. */

/* Calls random_below_limit with bound and returns its result. */
s32 roll_random_below_bound(s32 bound) {
    return random_below_limit(bound);
}
