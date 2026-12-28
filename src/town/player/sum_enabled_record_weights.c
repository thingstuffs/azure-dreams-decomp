#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player.h"
#include "town/map/variant_data.h"
#include "shared/game_state.h"
#include "town/map/building_display_data.h"

/* Sum the weights selected by type flags for enabled records. */
s32 sum_enabled_building_weights(void) {
    s32 total_weight = 0;
    TownBuildingRecord *type_table = town_scene_root->banks[0];
    u8 weights[8] = { 1, 2, 2, 3, 3, 3, 3, 4 };
    s32 record_index;
    u8 flags;
    GameState *game;

    record_index = total_weight;
    do {
        game = town_scene_root->town_state;
        flags = type_table[game->building_slots[record_index][0]].weight_flags;
        if (flags & 1) {
            total_weight += weights[(flags >> 3) & 7];
        }
        record_index++;
    } while (record_index < 0x22);
    return total_weight;
}
