#include "common.h"
#include "shared/game_state.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town.h"

/* Return whether any of the 34 two-byte entries at +0X33A4 of the town state record holds the requested value
 * in byte 0 (this module's copy of has_pending_building in src/town/scene/common/has_pending_building.c, which
 * tests byte 1). */
s32 is_building_in_slot_first_byte(s32 building_id) {
    s32 entry_index;
    u8 (*entry)[2];

    entry = town_scene_root->town_state->building_slots;
    for (entry_index = 0; entry_index < TOWN_LOT_COUNT; entry_index++) {
        if ((*entry)[BUILDING_SLOT_CURRENT] == building_id) {
            return 1;
        }
        entry++;
    }
    return 0;
}
