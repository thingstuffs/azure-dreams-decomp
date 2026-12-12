#include "common.h"
#include "dungeon/monster/tyrant/spawn.h"

/* entry; owner: dungeon/func_8107D000. */
void *(*const tyrant_slot_a_spawn_entry[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    spawn_tyrant_in_slot_a
};
