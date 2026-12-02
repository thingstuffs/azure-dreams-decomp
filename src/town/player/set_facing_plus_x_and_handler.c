#include "common.h"
#include "town/player.h"
#include "town/player/state.h"


/* Initialize the object's data pointer and set its initial value to 0x400. */
void set_facing_plus_x_and_handler(TownPlayerRecord *object) {
    object->sub_callback = &forward_state_value_to_handler_b;
    object->facing = 0x400;
}
