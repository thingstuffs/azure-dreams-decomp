#include "shared/town_building_ids.h"
#include "common.h"
#include "town/map.h"
#include "town/map/variant_data.h"
#include "shared/game_state.h"

enum { BUILDING_PAIR_COUNT = 5 };

/* Stores a normalized code in its designated slot, avoiding duplicate code 9 entries. */
void store_normalized_building_code(s32 code) {
    s8 stored_code;
    TownFiveWords slot_ids;
    s32 list_index;

    stored_code = code;
    slot_ids = building_pair_indices;
    switch ((s16)code) {
    case TOWN_BUILDING_CASINO:
    case TOWN_BUILDING_GYM:
    case TOWN_BUILDING_ARCADE:
    case TOWN_BUILDING_THEATER:
    case TOWN_BUILDING_BOWLING_ALLEY:
    case 42:
    case 43:
        stored_code = TOWN_BUILDING_ARCADE;
        list_index = 0;
        do {
            if (GAME_STATE->building_slots[slot_ids.lot_indices[list_index]][BUILDING_SLOT_CURRENT] ==
                TOWN_BUILDING_ARCADE) return;
            if (GAME_STATE->building_slots[slot_ids.lot_indices[list_index]][BUILDING_SLOT_PENDING] ==
                TOWN_BUILDING_ARCADE) return;
            list_index += 1;
        } while (list_index < BUILDING_PAIR_COUNT);
        for (list_index = 0; list_index < BUILDING_PAIR_COUNT; list_index++) {
            if (GAME_STATE->building_slots[slot_ids.lot_indices[list_index]][BUILDING_SLOT_PENDING] == 0) {
                GAME_STATE->building_slots[slot_ids.lot_indices[list_index]][BUILDING_SLOT_PENDING] = stored_code;
                return;
            }
        }
        return;
    default:
        return;
    case 55:
        stored_code = TOWN_BUILDING_CIRCUIT;
                /* fallthrough */
    case TOWN_BUILDING_CIRCUIT:
    case 44:
        GAME_STATE->building_slots[TOWN_LOT_CIRCUIT][BUILDING_SLOT_PENDING] = stored_code;
        return;
    case 17:
    case TOWN_BUILDING_TEMPLE:
        GAME_STATE->building_slots[TOWN_LOT_TEMPLE][BUILDING_SLOT_PENDING] = stored_code;
        return;
    case 56:
        stored_code = TOWN_BUILDING_PLAYER_HOME_EXPANDED_2;
        GAME_STATE->building_slots[TOWN_LOT_PLAYER_HOME][BUILDING_SLOT_PENDING] = stored_code;
        return;
    case TOWN_BUILDING_PLAYER_HOME:

    case TOWN_BUILDING_PLAYER_HOME_EXPANDED:
    case TOWN_BUILDING_PLAYER_HOME_EXPANDED_2:
    case 64:
    case 65:
    case 66:
        GAME_STATE->building_slots[TOWN_LOT_PLAYER_HOME][BUILDING_SLOT_PENDING] = stored_code;
        return;
    case 57:
        stored_code = TOWN_BUILDING_PLAYER_HOME_EXPANDED;
        GAME_STATE->building_slots[TOWN_LOT_PLAYER_HOME][BUILDING_SLOT_PENDING] = stored_code;
        return;
    case 63:
        stored_code = TOWN_BUILDING_PLAYER_HOME;
        GAME_STATE->building_slots[TOWN_LOT_PLAYER_HOME][BUILDING_SLOT_PENDING] = stored_code;
        return;
    case 4:
    case TOWN_BUILDING_FOUNTAIN:
        GAME_STATE->building_slots[TOWN_LOT_FOUNTAIN][BUILDING_SLOT_PENDING] = stored_code;
        return;
    case TOWN_BUILDING_CLINIC:
    case TOWN_BUILDING_HOSPITAL:
        GAME_STATE->building_slots[TOWN_LOT_HOSPITAL][BUILDING_SLOT_PENDING] = stored_code;
        return;
    case TOWN_BUILDING_LIBRARY:
    case TOWN_BUILDING_FIRST_VACANT_LOT:
        GAME_STATE->building_slots[TOWN_LOT_LIBRARY][BUILDING_SLOT_PENDING] = stored_code;
        return;
    case TOWN_BUILDING_MONSTER_HUT:
    case TOWN_BUILDING_HUT:
    case TOWN_BUILDING_HUT_2:
    case TOWN_BUILDING_HUT_3:
    case TOWN_BUILDING_HUT_4:
        GAME_STATE->building_slots[TOWN_LOT_MONSTER_HUT][BUILDING_SLOT_PENDING] = stored_code;
        break;
    }
}
