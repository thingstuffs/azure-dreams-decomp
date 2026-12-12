#include "common.h"
#include "dungeon/monster/dreamin.h"

/* entry; owner: dungeon/func_80DAD000. */
void *(*const D_80152800[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    spawn_dreamin_slot_b
};
