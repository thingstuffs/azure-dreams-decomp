#include "common.h"
#include "dungeon/monster/ifrit.h"

/* entry; owner: dungeon/func_80A1D000. */
void *(*const ifrit_slot_g_entry_pointer[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    build_projected_tile_packets
};
