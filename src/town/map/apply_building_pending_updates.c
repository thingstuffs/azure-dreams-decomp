#include "common.h"
#include "shared/game_state.h"
#include "town/map.h"

/* Apply and clear pending byte updates, then copy the pending palette pair. */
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
    byte_index = 0;
    do {
        source_value = GAME_STATE->building_palette[1][byte_index];
        GAME_STATE->building_palette[0][byte_index] = source_value;
        byte_index += 1;
    } while (byte_index < 2);
}
