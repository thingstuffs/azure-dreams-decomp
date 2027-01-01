#ifndef SHARED_TOWN_STATE_H
#define SHARED_TOWN_STATE_H

#include "shared/game_state.h"
#include "town/shop/item_lookup.h"
#include "town/minigame/betting_game.h"

/* The three reward amounts of the old wheel pickup, copied from bouncing_score_pickup_reward_units and picked by the
 * kind of the pickup. */
typedef struct TownRewardValues {
    int reward_thousands_by_kind[WHEEL_COIN_KIND_COUNT];
} TownRewardValues;

#endif
