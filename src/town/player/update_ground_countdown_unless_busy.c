#include "town/player/position_handlers.h"
struct TownPlayerRecord;
#include "shared/position_query.h"
#include "common.h"
#include "town/scene/collision.h"
#include "town/player/coordinates.h"
#include "town.h"
#include "town/player.h"
#include "town/player/state.h"
#include "town/player/position.h"
#include "town/shop.h"



/* Update the object, handle its value threshold, and advance the countdown. */
void update_ground_countdown_unless_busy(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 target_value;

    resolve_collision_axis_order(position);
    apply_velocity_friction(position);
    if (is_map_state_in_special_range() == 0) {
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
    }

    player->timer--;
    if ((s16)player->timer < 0) {
        install_actor_interaction_handler(player, position, sprite);
    }
}
