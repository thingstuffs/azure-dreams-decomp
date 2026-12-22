#include "shared/town_handler.h"
#include "town/player/position_handlers.h"
#include "shared/position_query.h"
#include "common.h"
#include "town/scene/collision.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "town/person/effects.h"
#include "town/player/coordinates.h"
#include "town.h"
#include "town/system.h"

#include "town/player/store_the_valid_shared_angle_in_offset_hex_10_api.h"
#include "town/player/clear_global_slot_n_5_copy_source_slot_n_2_global_slot_n_2_api.h"
#include "town/player/compute_and_clamps_vector_based_adjustment_updates_town_api.h"
#include "town/player/position/handle_resolves_movement_collisions_along_one_axis_using_boundary_probes_tile_api.h"
#include "town/player.h"
#include "town/player/position.h"
#include "shared/pad_state.h"

/* Resolves actor movement, handles button 0x40, and starts an action with radial effects at a surface. */
void update_actor_movement_with_radial_effects(TownPlayerRecord *object_id, ObjectPosition *motion, SpriteFrameState *sprite) {
    s16 update_threshold;
    GameWork *town_state;

    town_state = &g_game_work;
    resolve_collision_axis_order(motion);
    store_input_angle(object_id);
    accelerate_toward_input_keep_speed(motion);
    if (town_state->pressed_buttons & PAD_CROSS) {
        init_sound_threshold_action(object_id, motion, sprite);
    }
    update_threshold = query_capped_surface_height(motion, &position_query_scratch);
    if (motion->z.w.i >= update_threshold) {
        play_overlay_height_sound();
        set_height_and_slope_velocity((motion), update_threshold, &position_query_scratch);
        spawn_person_radial_effects(motion);
        initialize_actor_movement_interaction_action(object_id, motion, sprite);
    } else if (town_actor_control.collider.pending_flags[1] != 0) {
        play_overlay_height_sound();
        motion->velocity_z.v = 0;
        copy_z_to_collision_motion((motion));
        initialize_actor_movement_interaction_action(object_id, motion, sprite);
    } else {
        add_vertical_gravity(motion);
    }
}
