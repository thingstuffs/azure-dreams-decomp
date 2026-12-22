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
#include "dungeon/actor/object/initialize_action_object_type_three.h"

/* Advance the state counter and update the entity, handling threshold and flag transitions. */
void update_airborne_object_with_land_timer(TownPlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite) {
    s16 threshold;
    u16 counter;

    counter = ((u16)player->timer) + 1;
    player->timer = counter;
    if ((s16) counter == 6) {
        dispatch_selected_entry_if_nonzero(action_object_handler_table, player, sprite);
    }
    resolve_collision_axis_order(motion);
    store_input_angle(player);
    accelerate_toward_input_keep_speed(motion);
    threshold = query_capped_surface_height(motion, &position_query_scratch);
    if (motion->z.w.i >= threshold) {
        play_overlay_height_sound();
        set_height_and_slope_velocity((motion), threshold, &position_query_scratch);
        spawn_person_radial_effects(motion);
        initialize_action_object_type_six(player, motion, sprite);
        return;
    }
    if (town_actor_control.collider.pending_flags[1] != 0) {
        play_overlay_height_sound();
        motion->velocity_z.v = 0;
        copy_z_to_collision_motion((motion));
        initialize_action_object_type_six(player, motion, sprite);
        return;
    }
    add_vertical_gravity(motion);
}
