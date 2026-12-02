#include "common.h"
#include "town/player/state_callback_g00544.h"
#include "town/player/item.h"
#include "town/player.h"

/* Installs initialize_returned_item_action as the deferred player action and returns zero. */
s32 set_return_item_callback(void) {
    town_player_action_callback = initialize_returned_item_action;
    return 0;
}
