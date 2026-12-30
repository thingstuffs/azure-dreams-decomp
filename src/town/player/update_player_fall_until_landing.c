#include "shared/position_query.h"
#include "common.h"
#include "town/scene/collision.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "shared/town_handler.h"
#include "town/person/effects.h"
#include "town/player/coordinates.h"
#include "town.h"
#include "town/player.h"
#include "town/player/position_handlers.h"
#include "town/system.h"
#include "town/player/store_the_valid_shared_angle_in_offset_hex_10_api.h"
#include "shared/sprite_frame_state.h"
#include "town/player/clear_global_slot_n_5_copy_source_slot_n_2_global_slot_n_2_api.h"
#include "town/player/compute_and_clamps_vector_based_adjustment_updates_town_api.h"
#include "town/player/position/handle_resolves_movement_collisions_along_one_axis_using_boundary_probes_tile_api.h"
#include "town/player/position.h"
#include "town/player/begin_town_player_actions.h"
#include "town/map/surface_queries.h"

/* Steer the airborne player, change frames when the timer reaches six and start the six-tick landing on reaching the
 * surface or when contact_counts[1] of the collider is not zero. */
void update_player_fall_until_landing(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 threshold;
    s16 counter;

    counter = player->timer + 1;
    player->timer = counter;
    if (counter == 6) {
        dispatch_selected_entry_if_nonzero(action_object_direction_frames, player, sprite);
    }
    resolve_collision_axis_order(position);
    store_input_angle(player);
    accelerate_toward_input_with_speed_cap(position);
    threshold = query_capped_surface_height(position, &position_query_scratch);
    if (position->z.w.i >= threshold) {
        play_overlay_height_sound();
        set_height_and_slope_velocity((position), threshold, &position_query_scratch);
        spawn_person_radial_effects(position);
        begin_six_tick_player_landing(player, position, sprite);
        return;
    }
    if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] != 0) {
        play_overlay_height_sound();
        position->velocity_z.v = 0;
        copy_z_to_collision_motion((position));
        begin_six_tick_player_landing(player, position, sprite);
        return;
    }
    add_vertical_gravity(position);
}
