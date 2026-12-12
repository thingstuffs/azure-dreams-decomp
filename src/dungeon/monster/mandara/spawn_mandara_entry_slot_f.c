#include "common.h"
#include "dungeon/monster/mandara.h"

/* entry; owner: dungeon/func_80FB7000. */
void *(*const mandara_slot_f_entry_pointer[1])(s32, s16, s16, s16) __attribute__((aligned(4))) = {
    create_mandara_actor_with_parts
};
