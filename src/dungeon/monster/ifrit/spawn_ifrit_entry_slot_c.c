#include "common.h"

extern s32 queue_linked_object_draw_packets(u8 *, u16 *);

/* entry; owner: dungeon/func_80A35000. */
const void *const ifrit_slot_c_spawn_entry[1] __attribute__((aligned(4))) = {
    queue_linked_object_draw_packets
};
