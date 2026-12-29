#include "shared/town_building_ids.h"
#include "town/shop/home_rank.h"
#include "common.h"
#include "shared/game_state.h"
#include "town/shop.h"


/* get_player_homerank: Return the index of the player home value or the first zero in the four-byte table. */
s32 get_player_homerank(void) {
    u8 home_values[4] = {
        TOWN_BUILDING_PLAYER_HOME, TOWN_BUILDING_PLAYER_HOME_EXPANDED, TOWN_BUILDING_PLAYER_HOME_EXPANDED_2, 0
    };
    s32 home_rank;
    s32 building_id;

    building_id = GAME_STATE->building_slots[TOWN_LOT_PLAYER_HOME][BUILDING_SLOT_CURRENT];
    home_rank = HOME_RANK_BASE;
    while (home_values[home_rank] != 0) {
        if (home_values[home_rank] == building_id) {
            break;
        }
        home_rank++;
    }
    return home_rank;
}
