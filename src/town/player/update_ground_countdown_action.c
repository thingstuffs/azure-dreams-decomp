#include "town/player/position_handlers.h"
#include "shared/position_query.h"
#include "common.h"
#include "town/scene/collision.h"
#include "town/player/coordinates.h"
#include "town.h"
#include "town/player.h"
#include "town/player/position.h"
#include "shared/sprite_frame_state.h"

/* Update the object, check its target value, and advance the countdown. */
void update_ground_countdown_action(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 target_value;

    resolve_collision_axis_order(position);
    apply_velocity_friction(position);
    target_value = query_capped_surface_height(position, &position_query_scratch);
    if (target_value - position->z.w.i >= 4) {
        if (town_actor_control.collider.pending_flags[1] == 0) {
            initialize_action_object(player, position, sprite);
            return;
        }
    } else {
        if (town_actor_control.collider.pending_flags[1] == 0) {
            set_height_and_slope_velocity(position, target_value, &position_query_scratch);
        }
    }

    player->timer--;
    if ((s16)player->timer < 0) {
        initialize_timed_scene_action(player, position, sprite);
    }
}
