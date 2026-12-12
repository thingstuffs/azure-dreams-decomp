#include "common.h"
#include "dungeon/monster/killer.h"

/* entry; owner: dungeon/func_80FED000. */
void *(*const killer_slot_d_spawn_entry[1])(s16, s32, s32, s16) __attribute__((aligned(4))) = {
    spawn_killer_slot_d
};
