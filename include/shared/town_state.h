#ifndef SHARED_TOWN_STATE_H
#define SHARED_TOWN_STATE_H

#include "shared/game_state.h"
#include "town/shop/item_lookup.h"

/* The three reward amounts of the old wheel pickup, copied from bouncing_score_pickup_reward_units and picked by the
 * kind of the pickup. */
typedef struct TownRewardValues {
    int values[3];
} TownRewardValues;

#endif
