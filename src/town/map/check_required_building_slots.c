#include "shared/town_building_ids.h"
#include "town/map/building_grid.h"
#include "common.h"
#include "town/map.h"
#include "modules/town_ovl_3fe0d0_p00.h"

#include "shared/object_node.h"
#include "shared/game_state.h"
#include "town/data.h"

#define REQUIRED_VENUE_COUNT 4
#define VENUE_LOT_COUNT 5

/* Require the fully expanded home and hut, library and circuit on their lots, plus the casino, gym, theater and
 * bowling alley among five candidate lots. Pending orders qualify. */
s32 check_required_building_slots(void) {
    TownFiveWords slot_indices = building_pair_indices;
    s32 required_buildings[REQUIRED_VENUE_COUNT] = {
        TOWN_BUILDING_CASINO, TOWN_BUILDING_GYM, TOWN_BUILDING_THEATER, TOWN_BUILDING_BOWLING_ALLEY
    };
    s32 i;
    s32 j;

    if (GAME_STATE->building_slots[TOWN_LOT_PLAYER_HOME][BUILDING_SLOT_CURRENT] !=
            TOWN_BUILDING_PLAYER_HOME_EXPANDED_2 &&
        GAME_STATE->building_slots[TOWN_LOT_PLAYER_HOME][BUILDING_SLOT_PENDING] !=
            TOWN_BUILDING_PLAYER_HOME_EXPANDED_2) {
        return 0;
    }
    if (GAME_STATE->building_slots[TOWN_LOT_MONSTER_HUT][BUILDING_SLOT_CURRENT] != TOWN_BUILDING_HUT_4 &&
        GAME_STATE->building_slots[TOWN_LOT_MONSTER_HUT][BUILDING_SLOT_PENDING] != TOWN_BUILDING_HUT_4) {
        return 0;
    }
    if (GAME_STATE->building_slots[TOWN_LOT_LIBRARY][BUILDING_SLOT_CURRENT] != TOWN_BUILDING_LIBRARY &&
        GAME_STATE->building_slots[TOWN_LOT_LIBRARY][BUILDING_SLOT_PENDING] != TOWN_BUILDING_LIBRARY) {
        return 0;
    }
    if (GAME_STATE->building_slots[TOWN_LOT_CIRCUIT][BUILDING_SLOT_CURRENT] != TOWN_BUILDING_CIRCUIT &&
        GAME_STATE->building_slots[TOWN_LOT_CIRCUIT][BUILDING_SLOT_PENDING] != TOWN_BUILDING_CIRCUIT) {
        return 0;
    }
    for (i = 0; i < REQUIRED_VENUE_COUNT; i++) {
        for (j = 0; j < VENUE_LOT_COUNT; j++) {
            if (GAME_STATE->building_slots[slot_indices.lot_indices[j]][BUILDING_SLOT_CURRENT] ==
                    required_buildings[i] ||
                GAME_STATE->building_slots[slot_indices.lot_indices[j]][BUILDING_SLOT_PENDING] ==
                    required_buildings[i]) {
                break;
            }
        }
        if (j == VENUE_LOT_COUNT) {
            return 0;
        }
    }
    return 1;
}
