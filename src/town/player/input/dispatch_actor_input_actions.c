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
extern void submit_object_resource_data();
struct TownObjectRecord; struct ObjectPosition; void initialize_actor_action_state(struct TownPlayerRecord *, struct ObjectPosition *, struct SpriteFrameState *);
void initialize_actor_movement_interaction_action(struct TownPlayerRecord *, ObjectPosition *, void *);
#include "town/player/store_the_valid_shared_angle_in_offset_hex_10_api.h"
#include "town/player/compute_and_clamps_vector_based_adjustment_updates_town_api.h"
#include "town/player/position/handle_resolves_movement_collisions_along_one_axis_using_boundary_probes_tile_api.h"
#include "town/player.h"
#include "town/player/position_handlers.h"
#include "town/player/motion.h"
#include "town/player/position.h"




/* Dispatch actor actions from input flags and position checks. */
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
        if (town_actor_control.collider.pending_flags[1] == 0) {
            initialize_action_object(actor, position, sprite);
            return;
        }
    } else if (town_actor_control.collider.pending_flags[1] == 0) {
        set_height_and_slope_velocity((position), height, (struct TownVec * *)(&position_query_scratch));
    }

    input_flags = (input_state->pressed_buttons);
    if (input_flags & 0x10) {
        initialize_actor_action_state(actor, (position), sprite);
        return;
    }

    if (input_flags & 0x40) {
        action_result = select_adjacent_source_entry(actor, &town_actor_control.collider);
        if (action_result != 0) {
            if (action_result == 2) {
                initialize_actor_movement_interaction_action(actor, position, sprite);
                return;
            } else {
                initialize_action_object_with_counter(actor, (position), sprite);
                return;
            }
        } else if (test_resident_bitmap_bit(F_t_attack_enable) != 0) {
            init_threshold_countdown_action(actor, position, sprite);
            return;
        }
        return;
    }

    action_result = select_entry_by_input_direction(&town_actor_control.collider);
    if (action_result != 0) {
        if (action_result == -1) {
            store_input_angle(actor);
            initialize_record_and_select_active_data(actor, (position), sprite);
            actor->carried_object = 0;
            submit_object_resource_data(town_actor_control.collider.head.selected);
            return;
        } else {
            init_movement_action(actor, position, sprite);
            return;
        }
        return;
    }

    input_flags = input_state->buttons;
    if (input_flags & 0x20) {
        if (actor->sprite_mode == 1) {
            tile_id = read_map_cell_at_world_position(position->x.w.i, position->y.w.i);
            if (check_masked_value_in_current_range((u16)tile_id) != 0 &&position->z.v > 0) {
                init_input_angle_random_timer_action(actor, (position), sprite);
                return;
            } else {
                init_ground_input_fallback(actor, position, sprite);
                return;
            }
        } else {
            initialize_randomized_object_action(actor, (position), sprite);
            store_input_angle(actor);
            accelerate_toward_input_angle((position));
            return;
        }
        return;
    }

    if (input_flags & 0xF000) {
        remaining_count = actor->step_sound_timer - 1;
        actor->step_sound_timer = remaining_count;
        play_periodic_sound(remaining_count, 12);
        store_input_angle(actor);
        accelerate_toward_input_keep_speed(position);
        damp_velocity_toward_input_limits(position);
        return;
    } else {
        initialize_scene_action_record(actor, position, sprite);
    }
}
