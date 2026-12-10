#include "common.h"

extern s32 queue_projected_point_primitives_2(u8 *, u16 *);

/* entry; owner: dungeon/func_80A23000. */
const void *const ifrit_slot_f_entry_pointer[1] __attribute__((aligned(4))) = {
    queue_projected_point_primitives_2
};
