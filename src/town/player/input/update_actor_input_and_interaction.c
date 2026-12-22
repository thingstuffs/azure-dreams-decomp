#include "shared/town_handler.h"
#include "town/player/action_initializers.h"
#include "town/player/direction_entry_status_g00538.h"
struct TownPlayerRecord;
#include "town/player/init_movement_action.h"
#include "town/player/initialize_record_and_select_active_data.h"
#include "script_symbols.h"
#include "town/scene/collision.h"
#include "shared/position_query.h"
#include "shared/game_work.h"
#include "town/player/coordinates.h"

#include "common.h"
#include "engine/window.h"
#include "engine/object.h"
#include "engine/resource.h"
#include "town.h"
#include "town/player/input.h"
#include "town/player/position.h"
#include "town/player/motion.h"
#include "shared/sprite_frame_state.h"

#include "town/scene/resource/resource_install_g00520.h"
#include "town/player.h"
#include "dungeon/actor/object/initialize_action_object_type_three.h"
/* Updates the actor and dispatches town actions from input and interaction state. */
void update_actor_input_and_interaction(TownPlayerRecord *action_state, ObjectPosition *motion, SpriteFrameState *sprite)
{
    GameWork *input_state = &g_game_work;
    struct TownVec **map_work;
    s16 sampled_height;
    u16 timer;
    s32 buttons;
    s32 action_result;
    resolve_collision_axis_order(motion);
    step_perpendicular_to_input(motion);
    map_work = &position_query_scratch;
    sampled_height = query_capped_surface_height(motion, map_work);
    if ((sampled_height - motion->z.w.i) >= 4) {
        if (town_actor_control.collider.pending_flags[1] == 0) {
            initialize_action_object(action_state, motion, sprite);
            return;
        }
    }
    else
        if (town_actor_control.collider.pending_flags[1] == 0) {
            set_height_and_slope_velocity(motion, sampled_height, map_work);
        }
    action_state->timer--;
    if (((s16) action_state->timer) <= 0) {
        timer = scale_random_by_limit(4) + 6;
        action_state->timer = timer;
        spawn_directional_effects(motion, ((u16) scale_random_by_limit(2)) + 2);
    }
    buttons = input_state->pressed_buttons;
    if (buttons & 0x10) {
        initialize_actor_action_state(action_state, motion, sprite);
        return;
    }
    if (buttons & 0x40) {
        action_result = select_adjacent_source_entry(action_state, &town_actor_control.collider);
        if (action_result != 0) {
            if (action_result == 2) {
                initialize_actor_movement_interaction_action(action_state, motion, sprite);
                return;
            }
            initialize_action_object_with_counter(action_state, motion, sprite);
            return;
        }
        if (test_resident_bitmap_bit(F_t_attack_enable) != 0) {
            init_threshold_countdown_action(action_state, motion, sprite);
            return;
        }
        return;
    }
    action_result = select_entry_by_input_direction(&town_actor_control.collider);
    if (action_result != 0) {
        if (action_result == (-1)) {
            store_input_angle(action_state);
            initialize_record_and_select_active_data(action_state, (motion), sprite);
            action_state->carried_object = 0;
            /* The collider is the first member of its object. */
            submit_object_resource_data((TownObjectRecord *)town_actor_control.collider.head.selected);
            return;
        }
        init_movement_action(action_state, motion, sprite);
        return;
    }
    buttons = input_state->buttons;
    if (!(buttons & 0x20)) {
        initialize_motion_action(action_state, motion, sprite);
        store_input_angle(action_state);
        accelerate_toward_input_angle(motion);
        return;
    }
    if (buttons & 0xF000) {
        timer = --action_state->step_sound_timer;
        play_periodic_sound((s16) timer, 8);
        store_input_angle(action_state);
        accelerate_toward_input_angle(motion);
        return;
    }
    action_result = estimate_vector_length(motion->velocity_x.v, motion->velocity_y.v);
    if (action_result > 0xFFFFF) {
        init_unchanged_action_fallback(action_state, motion, sprite);
        return;
    }
    initialize_scene_action_record(action_state, motion, sprite);
}
