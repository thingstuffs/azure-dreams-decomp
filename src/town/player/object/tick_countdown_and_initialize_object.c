#include "common.h"
#include "m2c_compat.h"
#include "shared/position_views.h"
#include "town/player/object.h"

/* extern */

   /* arg0 in tick_countdown_and_initialize_object */

/* Decrement the countdown and call initialize_object_transform_and_handler when it reaches zero. */
void tick_countdown_and_initialize_object(TownPlayerRecord *state, ObjectPosition *context, struct SpriteFrameState *sprite) {
    u16 remaining_ticks;

    remaining_ticks = state->timer - 1;
    state->timer = remaining_ticks;
    if ((remaining_ticks << 0x10) <= 0) {
        initialize_object_transform_and_handler(state, context, sprite);
    }
}
