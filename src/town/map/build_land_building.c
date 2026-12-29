#include "shared/town_building_ids.h"
#include "common.h"
#include "shared/game_state.h"
#include "town/map.h"

/* BuildLandBuilding: order a building for a lot. All but the homes and huts are also entered as the one ordered last. */
void BuildLandBuilding(s32 lot, s16 building_id)
{
    s16 lot_index = lot;

    switch (building_id) {
    default:
        {
            GameState *game = GAME_STATE;
            s32 index = lot_index;
            u8 previous_building;

            game->building_slots[index][BUILDING_SLOT_PENDING] = building_id;
            previous_building = GAME_STATE->recent_building_ids[1][0];
            GAME_STATE->recent_building_ids[1][0] = building_id;
            GAME_STATE->recent_building_ids[1][1] = previous_building;
            return;
        }
    case TOWN_BUILDING_PLAYER_HOME:
    case TOWN_BUILDING_PLAYER_HOME_EXPANDED:
    case TOWN_BUILDING_PLAYER_HOME_EXPANDED_2:
        {
            GAME_STATE->building_slots[(s16)lot][BUILDING_SLOT_PENDING] = building_id;
            return;
        }
    case TOWN_BUILDING_MONSTER_HUT:
    case TOWN_BUILDING_HUT:
    case TOWN_BUILDING_HUT_2:
    case TOWN_BUILDING_HUT_3:
    case TOWN_BUILDING_HUT_4:
        GAME_STATE->building_slots[TOWN_LOT_MONSTER_HUT][BUILDING_SLOT_PENDING] = building_id;
        return;
    }
}
