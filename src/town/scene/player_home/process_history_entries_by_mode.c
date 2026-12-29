#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/history.h"
#include "town/scene.h"
#include "town.h"


/* Invoke the callback for nonzero row entries using the selected mode and bounds. */
#include "town/scene/flags/call_reset_dispatch_state_flags_g01229.h"
#include "shared/town_building_ids.h"

void process_history_entries_by_mode(void) {
    GameState *game;
    s32 mode;
    s32 i;
    s32 j;
    u8 entry;

    game = town_scene_root->town_state;
    if (is_building_in_slot_first_byte(TOWN_BUILDING_PLAYER_HOME) != 0) {
        mode = 0;
    } else if (is_building_in_slot_first_byte(TOWN_BUILDING_PLAYER_HOME_EXPANDED) != 0) {
        mode = 1;
    } else {
        mode = 2;
    }
    for (i = 0; i < 16; i++) {
        for (j = 0; j < group_history_slots[i][mode].entry_count; j++) {
            entry = game->goods_history[i][j];
            if (entry == 0) {
                break;
            }
            town_scene_root->services->town_map_mod_yorozu_item(get_indexed_vertex_and_trace(i, j, mode), entry, mode);
        }
    }
}
