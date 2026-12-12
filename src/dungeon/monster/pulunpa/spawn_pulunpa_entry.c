#include "common.h"
#include "dungeon/monster/pulunpa.h"

/* entry; owner: dungeon/func_80CBD000. */
void *(*const pulunpa_slot_g_entry_pointer[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    spawn_pulunpa_in_slot_g
};
