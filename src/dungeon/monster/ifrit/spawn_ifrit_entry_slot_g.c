#include "common.h"
#include "dungeon/monster/ifrit.h"

void *(*const ifrit_slot_g_entry_pointer[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    build_projected_tile_packets
};
