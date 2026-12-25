#include "common.h"
#include "town/player.h"
#include "town/player/state.h"
#include "shared/direction.h"


/* Initialize the object's data pointer and set its initial value to 0x400. */
void set_facing_plus_x_and_handler(TownPlayerRecord *player) {
    player->sub_callback = &forward_state_value_to_handler_b;
    player->facing = ANGLE_QUARTER_TURN;
}
