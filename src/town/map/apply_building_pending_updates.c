#include "common.h"
#include "shared/game_state.h"
#include "town/map.h"

/* Make each lot's pending building ID current, and copy the two last ordered building IDs to the two last finished
 * ones. */
void apply_building_pending_updates(void) {
    s32 entry_index;
    s32 byte_index;
    u8 pending_value;
    u8 source_value;

    for (entry_index = 0; entry_index < 0x22; entry_index++) {
        pending_value = GAME_STATE->building_slots[entry_index][1];
        if (pending_value != 0) {
            GAME_STATE->building_slots[entry_index][0] = pending_value;
            GAME_STATE->building_slots[entry_index][1] = 0;
        }
    }
    for (byte_index = 0; byte_index < 2; byte_index++) {
        source_value = GAME_STATE->recent_building_ids[1][byte_index];
        GAME_STATE->recent_building_ids[0][byte_index] = source_value;
    }
}
