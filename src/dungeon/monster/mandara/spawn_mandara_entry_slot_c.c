#include "common.h"
#include "dungeon/monster/mandara.h"

void *(*const mandara_slot_c_spawn_entry[1])(s32, s16, s16, s16) __attribute__((aligned(4))) = {
    spawn_mandara_in_slot_c
};
