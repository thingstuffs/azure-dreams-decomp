#include "common.h"
#include "shared/game_state.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player.h"

/* Return whether any of the 34 building slots holds the value in its second byte. */
s32 has_pending_building(s32 building_id) {
    s32 entry_index;
    u8 (*entry)[2];

    entry = town_scene_root->town_state->building_slots;
    for (entry_index = 0; entry_index < TOWN_LOT_COUNT; entry_index++) {
        if ((*entry)[BUILDING_SLOT_PENDING] == building_id) {
            return 1;
        }
        entry++;
    }
    return 0;
}
