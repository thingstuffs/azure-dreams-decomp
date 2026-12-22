#include "common.h"
#include "dungeon/monster/killer.h"

void *(*const D_80152800[1])(s16, s32, s32, s16) __attribute__((aligned(4))) = {
    spawn_killer_slot_b
};
