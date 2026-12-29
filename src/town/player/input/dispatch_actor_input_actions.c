#include "shared/town_handler.h"
#include "town/scene/collision.h"
struct TownPlayerRecord;
#include "town/player/init_movement_action.h"
#include "town/player/initialize_record_and_select_active_data.h"
#include "town/player/object.h"
#include "town/player/action_initializers.h"
#include "script_symbols.h"
#include "shared/position_query.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/entity.h"


#include "engine/object/test_resident_bitmap_bit_api.h"
#include "town/player/coordinates.h"
#include "town/map.h"
#include "town/map/position.h"
#include "town/player/input.h"
#include "town.h"
#include "town/scene/resource/resource_install_g00520.h"
struct TownObjectRecord; struct ObjectPosition;
#include "town/player/store_the_valid_shared_angle_in_offset_hex_10_api.h"
#include "town/player/compute_and_clamps_vector_based_adjustment_updates_town_api.h"
#include "town/player/position/handle_resolves_movement_collisions_along_one_axis_using_boundary_probes_tile_api.h"
#include "town/player.h"
#include "town/player/position_handlers.h"
#include "town/player/motion.h"
#include "town/player/position.h"
#include "dungeon/actor/object/initialize_action_object_type_three.h"
#include "shared/pad_state.h"




/* While walking, check for a fall, jump, Cross action or directional interaction before handling Circle, continued
 * movement or a stop. */
void dispatch_actor_input_actions(TownPlayerRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    GameWork *input_state = &g_game_work;
    s32 input_flags;
    s32 action_result;
    s32 tile_id;
    s16 height;
    s16 remaining_count;

    resolve_collision_axis_order(position);
    step_perpendicular_to_input(position);

    height = query_capped_surface_height(position, &position_query_scratch);
    if ((height - position->z.w.i) >= 4) {
        if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
            initialize_action_object(actor, position, sprite);
            return;
        }
    } else if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
        set_height_and_slope_velocity((position), height, &position_query_scratch);
    }

    input_flags = input_state->controller.pressed;
    if (input_flags & PAD_TRIANGLE) {
        begin_town_player_jump(actor, (position), sprite);
        return;
    }

    if (input_flags & PAD_CROSS) {
        action_result = select_adjacent_source_entry(actor, &town_actor_control.collider);
        if (action_result != ADJACENT_NONE) {
            if (action_result == ADJACENT_OVERHEAD) {
                begin_town_player_carry(actor, position, sprite);
                return;
            } else {
                begin_town_player_pickup(actor, (position), sprite);
                return;
            }
        } else if (test_resident_bitmap_bit(F_t_attack_enable) != 0) {
            begin_town_attack_wind_up(actor, position, sprite);
            return;
        }
        return;
    }

    action_result = select_entry_by_input_direction(&town_actor_control.collider);
    if (action_result != DIRECTION_ENTRY_NONE) {
        if (action_result == DIRECTION_ENTRY_SCRIPT) {
            store_input_angle(actor);
            save_player_pose_and_schedule_mode_dispatch(actor, (position), sprite);
            actor->carried_object = 0;
            run_town_object_script(town_actor_control.collider.head.selected);
            return;
        } else {
            init_movement_action(actor, position, sprite);
            return;
        }
        return;
    }

    input_flags = input_state->controller.held;
    if (input_flags & PAD_CIRCLE) {
        if (actor->sprite_mode == TOWN_SPRITE_SWIMSUIT) {
            tile_id = read_map_cell_at_world_position(position->x.w.i, position->y.w.i);
            if (get_cell_height_limit_group(tile_id) != 0 && position->z.v > 0) {
                init_input_angle_random_timer_action(actor, (position), sprite);
                return;
            } else {
                init_ground_input_fallback(actor, position, sprite);
                return;
            }
        } else {
            start_player_run_with_random_timer(actor, (position), sprite);
            store_input_angle(actor);
            accelerate_toward_input_angle((position));
            return;
        }
        return;
    }

    if (input_flags & PAD_DIRECTIONS) {
        remaining_count = --actor->step_sound_timer;
        play_periodic_sound(remaining_count, 12);
        store_input_angle(actor);
        accelerate_toward_input_with_speed_cap(position);
        damp_velocity_toward_input_limits(position);
        return;
    } else {
        start_player_standing(actor, position, sprite);
    }
}
