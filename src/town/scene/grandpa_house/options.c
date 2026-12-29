#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/player.h"
#include "town/scene/history.h"
#include "town/scene/record_queries.h"
#include "shared/town_building_ids.h"

/* Scan goods history for the pending home variant. For group zero, call the map service for each of four offset
 * pairs per entry. */
void update_goods_history_cells(void) {
    GameState *game;
    HistoryVertex *position;
    s32 variant;
    s32 group;
    s32 index;
    s32 x;
    s32 y;

    game = town_scene_root->town_state;
    if (has_pending_building(TOWN_BUILDING_PLAYER_HOME) != 0) {
        variant = 0;
    } else if (has_pending_building(TOWN_BUILDING_PLAYER_HOME_EXPANDED) != 0) {
        variant = 1;
    } else {
        variant = 2;
    }
    town_scene_root->services->town_map_mod_yorozu_item(4, 4, 0);
    for (group = 0; group < 16; group++) {
        for (index = 0; index < grandpa_house_event_cell_group_slots[group][variant].entry_count; index++) {
            if (game->goods_history[group][index] == 0) {
                break;
            }
            position = get_indexed_vertex_and_trace(group, index, variant);
            if (group == 0) {
                for (x = 0; x < 2; x++) {
                    for (y = 0; y < 2; y++) {
                        town_scene_root->services->town_map_mod_yorozu_item(position->vx + x, position->vy + y, x + y);
                    }
                }
            }
        }
    }
}
