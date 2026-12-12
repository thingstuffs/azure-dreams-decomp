#include "common.h"
#include "dungeon/monster/stealth.h"


/* entry; owner: dungeon/func_80F2D000. */
void *(*const stealth_slot_a_spawn_entry[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    spawn_stealth_slot_a
};
