#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/history.h"
#include "town/scene.h"
#include "town.h"


/* Place goods from each history group using the home layout's positions. Stop each group at zero or its slot limit. */
#include "town/scene/flags/call_reset_dispatch_state_flags_g01229.h"
#include "shared/town_building_ids.h"
#include "town/map/state.h"

void process_history_entries_by_mode(void) {
    GameState *game;
    s32 mode;
    s32 i;
    s32 j;
    u8 entry;

    game = town_scene_root->town_state;
    if (is_building_in_slot_first_byte(TOWN_BUILDING_PLAYER_HOME) != 0) {
        mode = HOME_LAYOUT_ORIGINAL;
    } else if (is_building_in_slot_first_byte(TOWN_BUILDING_PLAYER_HOME_EXPANDED) != 0) {
        mode = HOME_LAYOUT_EXPANDED;
    } else {
        mode = HOME_LAYOUT_LARGE;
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
