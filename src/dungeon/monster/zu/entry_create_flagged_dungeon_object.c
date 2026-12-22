#include "common.h"
#include "dungeon/monster/zu.h"

void *(*const D_80152800[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    create_flagged_dungeon_object
};
