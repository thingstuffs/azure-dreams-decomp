#include "common.h"
#include "dungeon/monster/ifrit.h"


/* entry; owner: dungeon/func_80A2F000. */
void *(*const ifrit_slot_d_spawn_entry[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    spawn_ifrit_slot_d
};
