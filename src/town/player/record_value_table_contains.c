#include "common.h"
#include "shared/game_state.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player.h"

/* Return whether any of the 34 entries contains the requested byte value. */
s32 record_value_table_contains(s32 target_value) {
    s32 entry_index;
    u8 (*entry)[2];

    entry = ((GameState *)town_scene_root->town_state)->building_slots;
    for (entry_index = 0; entry_index < 0x22; entry_index++) {
        if ((*entry)[1] == target_value) {
            return 1;
        }
        entry++;
    }
    return 0;
}
