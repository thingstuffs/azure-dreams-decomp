#include "common.h"
#include "m2c_compat.h"
#include "town/player.h"
#include "town/player/state.h"



/* Initialize the state's data pointer and value to forward_state_value_to_handler_a and 0x800. */
void set_facing_minus_y_and_handler(TownPlayerRecord *state) {
    state->sub_callback = &forward_state_value_to_handler_a;
    state->facing = 0x800;
}
