#include "common.h"
#include "dungeon/monster/clown.h"

void *(*const clown_slot_d_spawn_entry[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    spawn_clown_slot_d
};
