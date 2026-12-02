#include "common.h"
#include "town/player/record.h"
#include "shared/position_views.h"
#include "shared/vector.h"
#include "town/player/position.h"
#include "town/scene/collision.h"
#include "town/player/action_initializers.h"
#include "shared/sprite_frame_state.h"

   /* arg0 in follow_linked_position_until_timeout */



/* Copy source coordinates, decrement the counter, and call the handler when it becomes negative. */
void follow_linked_position_until_timeout(TownPlayerRecord *state, ObjectPosition *out, SpriteFrameState *handler_arg) {
    s16 remaining;

    out->x.v = town_actor_control.collider.head.selected->position->x.v;
    out->y.v = town_actor_control.collider.head.selected->position->y.v;
    out->z.v = town_actor_control.collider.head.selected->position->z.v;
    remaining = state->timer - 1;
    state->timer = remaining;
    if (remaining < 0) {
        init_target_tile_action(state, out, handler_arg);
    }
}
