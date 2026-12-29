#ifndef TOWN_SHOP_HOME_RANK_H
#define TOWN_SHOP_HOME_RANK_H

#include "common.h"
#include "shared/town_lookup_data.h"

s32 get_player_homerank(void);

/* get_player_homerank returns the index of the current house in home_values. */
enum HomeRank {
    HOME_RANK_BASE = 0, /* Use the original house with ten storage spaces */
    HOME_RANK_EXPANDED = 1, /* Use the first expansion with thirty storage spaces */
    HOME_RANK_FULLY_EXPANDED = 2, /* Use the final expansion with sixty storage spaces and the larger spawn layout */
};

#endif
