#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player.h"
#include "town/map/variant_data.h"
#include "shared/game_state.h"
#include "town/map/building_display_data.h"

enum { TOWN_WEIGHT_COUNT = 8 };
enum { TOWN_WEIGHT_INDEX_MASK = 7 };

/* Returns the sum of the weights of the finished buildings with type flag 1 on the 34 lots. */
s32 sum_enabled_building_weights(void) {
    s32 total_weight = 0;
    TownBuildingRecord *type_table = town_scene_root->banks[0];
    u8 weights[TOWN_WEIGHT_COUNT] = { 1, 2, 2, 3, 3, 3, 3, 4 };
    s32 record_index;
    u8 flags;
    GameState *game;

    record_index = total_weight;
    do {
        game = town_scene_root->town_state;
        flags = type_table[game->building_slots[record_index][BUILDING_SLOT_CURRENT]].weight_flags;
        if (flags & 1) {
            total_weight += weights[(flags >> 3) & TOWN_WEIGHT_INDEX_MASK];
        }
        record_index++;
    } while (record_index < TOWN_LOT_COUNT);
    return total_weight;
}
