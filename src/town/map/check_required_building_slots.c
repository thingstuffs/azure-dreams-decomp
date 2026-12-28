#include "shared/town_building_ids.h"
#include "town/map/building_grid_g00638.h"
#include "common.h"
#include "town/map.h"
#include "modules/town_ovl_3fe0d0_p00.h"

#include "shared/object_node.h"
#include "shared/game_state.h"
#include "town/data.h"

/* Checks fixed value pairs and requires all four table values among five indexed pairs. */
s32 check_required_building_slots(void)
{
    TownFiveWords slot_indices = building_pair_indices;
    s32 required_values[4] = {
        TOWN_BUILDING_CASINO, TOWN_BUILDING_GYM, TOWN_BUILDING_THEATER, TOWN_BUILDING_BOWLING_ALLEY
    };
    s32 i;
    s32 j;

    if (GAME_STATE->building_slots[TOWN_LOT_PLAYER_HOME][0] != TOWN_BUILDING_PLAYER_HOME_EXPANDED_2 && GAME_STATE->building_slots[TOWN_LOT_PLAYER_HOME][1] != TOWN_BUILDING_PLAYER_HOME_EXPANDED_2) {
        return 0;
    }
    if (GAME_STATE->building_slots[TOWN_LOT_MONSTER_HUT][0] != TOWN_BUILDING_HUT_4 && GAME_STATE->building_slots[TOWN_LOT_MONSTER_HUT][1] != TOWN_BUILDING_HUT_4) {
        return 0;
    }
    if (GAME_STATE->building_slots[TOWN_LOT_LIBRARY][0] != TOWN_BUILDING_LIBRARY && GAME_STATE->building_slots[TOWN_LOT_LIBRARY][1] != TOWN_BUILDING_LIBRARY) {
        return 0;
    }
    if (GAME_STATE->building_slots[TOWN_LOT_CIRCUIT][0] != TOWN_BUILDING_CIRCUIT && GAME_STATE->building_slots[TOWN_LOT_CIRCUIT][1] != TOWN_BUILDING_CIRCUIT) {
        return 0;
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 5; j++) {
            if (GAME_STATE->building_slots[slot_indices.lot_indices[j]][0] == required_values[i] ||
                GAME_STATE->building_slots[slot_indices.lot_indices[j]][1] == required_values[i]) {
                break;
            }
        }
        if (j == 5) {
            return 0;
        }
    }
    return 1;
}
