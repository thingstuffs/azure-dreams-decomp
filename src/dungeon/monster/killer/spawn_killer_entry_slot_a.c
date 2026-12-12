#include "common.h"
#include "dungeon/monster/killer.h"

/* entry; owner: dungeon/func_80FFF000. */
void *(*const killer_slot_a_spawn_entry[1])(s16, s32, s32, s32) __attribute__((aligned(4))) = {
    spawn_killer_slot_a
};
