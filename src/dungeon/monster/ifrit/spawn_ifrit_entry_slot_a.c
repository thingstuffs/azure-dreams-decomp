#include "common.h"

extern void *queue_linked_point_packets(s16, s16, s16, s16);

/* entry; owner: dungeon/func_80A41000. */
const void *const ifrit_slot_a_spawn_entry[1] __attribute__((aligned(4))) = {
    queue_linked_point_packets
};
