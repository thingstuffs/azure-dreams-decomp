#include "common.h"
#include "dungeon/monster/garuda.h"

/* entry; owner: dungeon/func_8100B000. */
void *(*const garuda_slot_f_entry_pointer[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    spawn_garuda_slot_f
};
