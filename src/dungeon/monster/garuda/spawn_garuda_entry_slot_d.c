#include "common.h"
#include "dungeon/monster/garuda.h"

/* entry; owner: dungeon/func_81017000. */
void *(*const garuda_slot_d_spawn_entry[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    spawn_garuda_slot_d
};
