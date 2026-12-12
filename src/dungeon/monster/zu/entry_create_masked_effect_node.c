#include "common.h"
#include "dungeon/monster/zu.h"

/* entry; owner: dungeon/func_80F9F000. */
void *(*const zu_slot_c_spawn_entry[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    create_masked_effect_node
};
