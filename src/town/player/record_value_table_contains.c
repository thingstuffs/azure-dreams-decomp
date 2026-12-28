#include "common.h"
#include "shared/game_state.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player.h"

/* Return whether any of the 34 building slots holds the value in its second byte. */
s32 has_pending_building(s32 target_value) {
    s32 entry_index;
    u8 (*entry)[2];

    entry = town_scene_root->town_state->building_slots;
    for (entry_index = 0; entry_index < 0x22; entry_index++) {
        if ((*entry)[1] == target_value) {
            return 1;
        }
        entry++;
    }
    return 0;
}
