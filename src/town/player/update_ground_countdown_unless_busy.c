#include "town/player/position_handlers.h"
struct TownPlayerRecord;
#include "shared/position_query.h"
#include "common.h"
#include "town/scene/collision.h"
#include "town/player/coordinates.h"
#include "town.h"
#include "town/player.h"
#include "town/player/position.h"
#include "town/shop.h"

extern void install_actor_interaction_handler(void *state, void *object, struct SpriteFrameState *sprite);


/* Update the object, handle its value threshold, and advance the countdown. */
void update_ground_countdown_unless_busy(TownPlayerRecord *state, ObjectPosition *object, SpriteFrameState *sprite) {
    s16 target_value;
    u16 countdown;

    resolve_collision_axis_order(object);
    apply_velocity_friction(object);
    if (is_map_state_in_special_range() == 0) {
        target_value = query_capped_surface_height(object, &position_query_scratch);
        if (target_value - object->z.w.i >= 4) {
            if (town_actor_control.collider.pending_flags[1] == 0) {
                initialize_action_object(state, object, sprite);
                return;
            }
        } else {
            if (town_actor_control.collider.pending_flags[1] == 0) {
                set_height_and_slope_velocity(object, target_value, &position_query_scratch);
            }
        }
    }

    countdown = state->timer - 1;
    state->timer = countdown;
    if ((s16)countdown < 0) {
        install_actor_interaction_handler(state, object, sprite);
    }
}
