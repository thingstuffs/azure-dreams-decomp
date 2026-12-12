#include "common.h"
#include "dungeon/monster/zu.h"

/* entry; owner: dungeon/func_80F8D000. */
void *(*const zu_slot_f_entry_pointer[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    spawn_zu_slot_f
};
