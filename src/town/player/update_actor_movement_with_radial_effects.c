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
#include "town/map/surface_queries.h"

/* Moves the player in the air, steered by the pad; on landing or contact starts the next action, else adds gravity. */
void update_actor_movement_with_radial_effects(TownPlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite) {
    s16 update_threshold;
    GameWork *town_state;

    town_state = &g_game_work;
    resolve_collision_axis_order(motion);
    store_input_angle(player);
    accelerate_toward_input_with_speed_cap(motion);
    if (town_state->controller.pressed & PAD_CROSS) {
        begin_airborne_player_action(player, motion, sprite);
    }
    update_threshold = query_capped_surface_height(motion, &position_query_scratch);
    if (motion->z.w.i >= update_threshold) {
        play_overlay_height_sound();
        set_height_and_slope_velocity((motion), update_threshold, &position_query_scratch);
        spawn_person_radial_effects(motion);
        begin_town_player_carry(player, motion, sprite);
    } else if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] != 0) {
        play_overlay_height_sound();
        motion->velocity_z.v = 0;
        copy_z_to_collision_motion((motion));
        begin_town_player_carry(player, motion, sprite);
    } else {
        add_vertical_gravity(motion);
    }
}
