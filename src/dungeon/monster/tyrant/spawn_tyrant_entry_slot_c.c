#include "common.h"
#include "dungeon/monster/tyrant/spawn.h"

/* entry; owner: dungeon/func_81071000. */
void *(*const tyrant_slot_c_spawn_entry[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    update_variant_part_brightness
};
