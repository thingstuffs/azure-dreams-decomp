#include "common.h"
#include "town/player/item.h"
#include "town/player/state.h"
#include "town/player.h"


/* Selects start_item_pickup_unless_bag_full as town_player_action_callback and returns zero. */
s32 set_hold_item_callback(void) {
    town_player_action_callback = &start_item_pickup_unless_bag_full;
    return 0;
}
