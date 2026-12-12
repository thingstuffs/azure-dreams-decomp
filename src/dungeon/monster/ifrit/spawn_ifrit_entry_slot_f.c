#include "common.h"
#include "dungeon/monster/ifrit.h"

/* entry; owner: dungeon/func_80A23000. */
void *(*const ifrit_slot_f_entry_pointer[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    queue_projected_point_primitives_2
};
