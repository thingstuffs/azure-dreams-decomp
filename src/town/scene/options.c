#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/player.h"
#include "town/scene/history.h"
#include "town/scene/record_queries.h"

/* Processes active entries for the selected variant and updates 2x2 cells for the first group. */
void update_enabled_event_cells(void) {
    GameState *state;
    HistoryVertex *position;
    s32 variant;
    s32 group;
    s32 index;
    s32 x;
    s32 y;

    state = town_scene_root->town_state;
    if (record_value_table_contains(1) != 0) {
        variant = 0;
    } else if (record_value_table_contains(2) != 0) {
        variant = 1;
    } else {
        variant = 2;
    }
    town_scene_root->services->town_map_mod_yorozu_item(4, 4, 0);
    for (group = 0; group < 16; group++) {
        for (index = 0; index < grandpa_house_event_cell_group_slots[group][variant].flag; index++) {
            if (state->goods_history[group][index] == 0) {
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
