#include "shared/town_handler.h"
#include "shared/position_query.h"
#include "common.h"
#include "town/scene/collision.h"
#include "shared/town_handler_entries.h"
#include "shared/entity.h"
#include "shared/town_object.h"


#include "town/player/position/handle_resolves_movement_collisions_along_one_axis_using_boundary_probes_tile_api.h"
#include "town/player/move_both_components_toward_zero_direction_dependent_steps_clamping_zero_api.h"
#include "town/player/coordinates.h"
#include "town.h"
#include "town/player.h"
#include "town/player/compute_and_clamps_vector_based_adjustment_updates_town_api.h"
#include "shared/sprite_frame_state.h"
#include "town/player/action_initializers.h"
#include "town/player/position.h"
#include "town/map/surface_queries.h"



/* Leap attack wind up: follow the ground or start a fall, and call init_actor_action_state when the timer runs out. */
void update_ground_timed_action(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 ground_height;

    resolve_collision_axis_order(position);
    apply_velocity_friction(position);
    ground_height = query_capped_surface_height(position, &position_query_scratch);
    if ((ground_height - position->z.w.i) >= 4) {
        if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
            initialize_action_object(player, position, sprite);
            return;
        }
    } else if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
        set_height_and_slope_velocity((position), ground_height, &position_query_scratch);
    }
    if (player->timer == 0) {
        dispatch_selected_entry_if_nonzero(countdown_expiry_direction_frames, player, sprite);
    }
    player->timer--;
    if (player->timer <= 0) {
        init_actor_action_state(player, position, sprite);
    }
}
