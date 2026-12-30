#include "common.h"
#include "dungeon/monster/beldo_old.h"

/* Entry for the placed Beldo constructor at 0x8016FF84. */
void *(*const old_beldo_spawn_entry[1])(s16, s32, s16, u16) __attribute__((aligned(4))) = {
    spawn_old_beldo
};
