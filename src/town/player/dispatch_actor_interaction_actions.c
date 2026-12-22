#include "shared/town_handler.h"
#include "town/scene/collision.h"
struct TownPlayerRecord;
#include "town/player/init_movement_action.h"
#include "town/player/initialize_record_and_select_active_data.h"
#include "script_symbols.h"
#include "shared/position_query.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "town.h"
#include "town/player.h"
#include "town/player/motion.h"

#include "engine/object/test_resident_bitmap_bit_api.h"
#include "town/player/coordinates.h"
#include "shared/sprite_frame_state.h"
void submit_object_resource_data();
struct TownObjectRecord;
#include "shared/town_object.h"
struct TownObjectRecord; struct ObjectPosition;
struct TownObjectRecord;
#include "town/player/store_the_valid_shared_angle_in_offset_hex_10_api.h"
#include "town/player/move_both_components_toward_zero_direction_dependent_steps_clamping_zero_api.h"
#include "town/player/compute_and_clamps_vector_based_adjustment_updates_town_api.h"
#include "town/player/position/handle_resolves_movement_collisions_along_one_axis_using_boundary_probes_tile_api.h"
#include "town/player/position.h"
#include "dungeon/actor/object/initialize_action_object_type_three.h"
#include "shared/pad_state.h"

/* Update the actor and dispatch town actions from input and interaction state. */
void dispatch_actor_interaction_actions(TownPlayerRecord *actor, ObjectPosition *record, SpriteFrameState *sprite) {
    s16 height;
    s32 action_result;
    s32 interaction_result;
    struct TownVec **height_data;
    GameWork *input_state = &g_game_work;

    resolve_collision_axis_order(record);
    apply_velocity_friction(record);
    {
        void *height_record = record;

        height_data = &position_query_scratch;
        height = query_capped_surface_height(height_record, height_data);
    }
    if ((height - record->z.w.i) >= 4) {
        if (town_actor_control.collider.pending_flags[1] == 0) {
            initialize_action_object(actor, record, sprite);
            return;
        }
    } else if (town_actor_control.collider.pending_flags[1] == 0) {
        set_height_and_slope_velocity((record), height, height_data);
    }
    if ((input_state->pressed_buttons) & PAD_TRIANGLE) {
        initialize_actor_action_state(actor, (record), sprite);
        return;
    }
    if ((input_state->pressed_buttons) & PAD_CROSS) {
        action_result = select_adjacent_source_entry(actor, &town_actor_control.collider);
        if (action_result != 0) {
            if (action_result == 2) {
                initialize_actor_movement_interaction_action(actor, record, sprite);
                return;
            }
            initialize_action_object_with_counter(actor, record, sprite);
            return;
        }
        if (test_resident_bitmap_bit(F_t_attack_enable) != 0) {
            init_threshold_countdown_action(actor, record, sprite);
            return;
        }
    } else {
            interaction_result = select_entry_by_input_direction(&town_actor_control.collider);
        if (interaction_result != 0) {
            if (interaction_result == -1) {
                store_input_angle(actor);
                initialize_record_and_select_active_data(actor, (record), sprite);
                actor->carried_object = 0;
                submit_object_resource_data(town_actor_control.collider.head.selected);
                return;
            }
            init_movement_action(actor, record, sprite);
            return;
        }

        /* A held direction starts ordinary movement only when no interaction was selected. */
        if (input_state->buttons & PAD_DIRECTIONS) {
            initialize_motion_action(actor, record, sprite);
        }
    }
}
