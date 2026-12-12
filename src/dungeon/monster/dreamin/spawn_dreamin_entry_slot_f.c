#include "common.h"
#include "dungeon/monster/dreamin.h"


/* entry; owner: dungeon/func_80D95000. */
void *(*const dreamin_slot_f_entry_pointer[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    spawn_dreamin_in_slot_f
};
