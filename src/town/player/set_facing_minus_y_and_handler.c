#include "common.h"
#include "town/player.h"
#include "town/player/state.h"
#include "shared/direction.h"



/* Turns the player to half a turn and sets forward_state_value_to_handler_a as the sub-callback. */
void set_facing_minus_y_and_handler(TownPlayerRecord *player) {
    player->sub_callback = &forward_state_value_to_handler_a;
    player->facing = ANGLE_HALF_TURN;
}
