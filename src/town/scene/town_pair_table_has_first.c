#include "common.h"
#include "shared/game_state.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town.h"

/* Return whether any of the 34 two-byte entries at +0X33A4 of the town state record holds the requested value
 * in byte 0 (this module's copy of record_value_table_contains, src/town/player/record_value_table_contains.c, which tests byte 1). */
s32 town_pair_table_has_first(s32 target_value) {
    s32 entry_index;
    u8 (*entry)[2];

    entry = ((GameState *)town_scene_root->town_state)->building_slots;
    for (entry_index = 0; entry_index < 34; entry_index++) {
        if ((*entry)[0] == target_value) {
            return 1;
        }
        entry++;
    }
    return 0;
}
