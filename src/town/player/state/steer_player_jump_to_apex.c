#include "common.h"
#include "town/player/scene_action_setup.h"
#include "shared/entity.h"
#include "town/player/state.h"

#include "town/player/store_the_valid_shared_angle_in_offset_hex_10_api.h"
#include "town/player/clear_global_slot_n_5_copy_source_slot_n_2_global_slot_n_2_api.h"
#include "town/player/position/handle_resolves_movement_collisions_along_one_axis_using_boundary_probes_tile_api.h"
#include "town/player.h"
#include "town/player/position_handlers.h"
#include "town/scene/collision.h"
#include "town/player/position/jump_ceiling_probes_and_clamp.h"
#include "town/player/position.h"

/* Steer the jumping player, apply gravity unless blocked above and start the post-jump fall once vertical velocity
 * is nonnegative. */
void steer_player_jump_to_apex(TownPlayerRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    update_position_upper_bound(position);
    resolve_collision_axis_order(position);
    store_input_angle(actor);
    accelerate_toward_input_with_speed_cap(position);
    if (town_actor_control.collider.contact_counts[CONTACT_MIN_Z] != 0) {
        position->velocity_z.v = 0;
        copy_z_to_collision_motion((position));
    } else {
        add_vertical_gravity(position);
    }
    if (position->velocity_z.v >= 0) {
        begin_player_fall_after_jump(actor, position, sprite);
    }
}
