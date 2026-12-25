#include "common.h"
#include "town/player.h"
#include "town/player/state.h"
#include "shared/direction.h"



/* Initialize the state's data pointer and value to forward_state_value_to_handler_a and 0x800. */
void set_facing_minus_y_and_handler(TownPlayerRecord *player) {
    player->sub_callback = &forward_state_value_to_handler_a;
    player->facing = ANGLE_HALF_TURN;
}
