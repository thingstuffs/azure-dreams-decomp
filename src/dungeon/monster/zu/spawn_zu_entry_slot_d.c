#include "common.h"
#include "dungeon/monster/zu.h"

void *(*const zu_slot_d_spawn_entry[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    spawn_zu_slot_d
};
