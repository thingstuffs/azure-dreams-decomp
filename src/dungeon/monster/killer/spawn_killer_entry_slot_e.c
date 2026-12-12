#include "common.h"
#include "dungeon/monster/killer.h"

/* entry; owner: dungeon/func_80FE7000. */
void *(*const killer_slot_e_entry_pointer[1])(s16, s32, s32, s32) __attribute__((aligned(4))) = {
    spawn_killer_slot_e
};
