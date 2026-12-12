#include "common.h"
#include "dungeon/monster/zu.h"

/* entry; owner: dungeon/func_80FA5000. */
void *(*const D_80152800[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    create_flagged_dungeon_object
};
