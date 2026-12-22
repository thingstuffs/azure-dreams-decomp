#include "common.h"
#include "dungeon/monster/ifrit.h"

void *(*const ifrit_slot_a_spawn_entry[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    queue_linked_point_packets
};
