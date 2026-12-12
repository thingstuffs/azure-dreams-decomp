#include "common.h"
#include "dungeon/monster/mandara.h"

/* entry; owner: dungeon/func_80FD5000. */
void *(*const mandara_slot_a_spawn_entry[1])(s16, s16, s16, s32) __attribute__((aligned(4))) = {
    spawn_mandara_slot_a
};
