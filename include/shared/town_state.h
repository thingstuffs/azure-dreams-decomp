#ifndef SHARED_TOWN_STATE_H
#define SHARED_TOWN_STATE_H

#include "shared/game_state.h"
#include "town/shop/item_lookup.h"

/* Town pickups, score sprites and minigame columns index a three-word table copy. */
typedef struct TownRewardValues {
    int values[3];
} TownRewardValues;

#endif
