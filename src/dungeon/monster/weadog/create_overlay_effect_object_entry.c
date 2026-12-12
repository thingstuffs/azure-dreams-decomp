#include "common.h"
#include "dungeon/monster/weadog.h"

/* entry; owner-unresolved. */
void *(*const weadog_slot_g_entry_pointer[1])(s16, s16, s16, s32) __attribute__((aligned(4))) = {
    spawn_weadog_actor
};
