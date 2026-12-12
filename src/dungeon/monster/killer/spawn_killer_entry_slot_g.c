#include "common.h"
#include "dungeon/monster/killer.h"

/* Exact entry span; owner-unresolved. */
void *(*const killer_slot_g_entry_pointer[1])(s16, s32, s32, s32) __attribute__((aligned(4))) = {
    spawn_killer
};
