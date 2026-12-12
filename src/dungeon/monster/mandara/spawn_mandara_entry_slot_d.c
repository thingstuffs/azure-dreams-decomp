#include "common.h"
#include "dungeon/monster/mandara.h"

/* entry; owner: dungeon/func_80FC3000. */
void *(*const mandara_slot_d_spawn_entry[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    spawn_mandara_in_slot_d
};
