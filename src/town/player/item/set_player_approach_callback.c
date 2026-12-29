#include "common.h"
#include "town/player/state_callback_g00544.h"
#include "town/player/item.h"
#include "town/player.h"

/* Installs start_player_approach_to_selected_object as the deferred player action and returns zero. */
s32 set_player_approach_callback(void) {
    town_player_action_callback = start_player_approach_to_selected_object;
    return 0;
}
