#include "shared/town_handler.h"
#include "town/player/action_initializers.h"
#include "town/player/input/directional_collider_contacts.h"
struct TownPlayerRecord;
#include "town/player/init_movement_action.h"
#include "town/player/save_player_pose_and_schedule_mode_dispatch.h"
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
#include "town/player/begin_town_player_actions.h"
#include "shared/pad_state.h"
#include "town/map/surface_queries.h"
/* The player's running action: falls or follows the ground, handles Triangle, Cross and directions, and walks again
 * when Circle is released. */
void update_actor_input_and_interaction(TownPlayerRecord *action_state, ObjectPosition *position,
                                        SpriteFrameState *sprite) {
    GameWork *input_state = &g_game_work;
    struct SVECTOR **slope_vector;
    s16 sampled_height;
    s16 effect_timer;
    s16 step_sound_timer;
    s32 buttons;
    s32 action_result;
    s32 speed;
    resolve_collision_axis_order(position);
    step_perpendicular_to_input(position);
    slope_vector = &position_query_scratch;
    sampled_height = query_capped_surface_height(position, slope_vector);
    if ((sampled_height - position->z.w.i) >= 4) {
        if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
            init_action_object(action_state, position, sprite);
            return;
        }
    } else if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
        set_height_and_slope_velocity(position, sampled_height, slope_vector);
    }
    action_state->timer--;
    if (action_state->timer <= 0) {
        effect_timer = scale_random_by_limit(4) + 6;
        action_state->timer = effect_timer;
        spawn_directional_effects(position, ((u16)scale_random_by_limit(2)) + 2);
    }
    buttons = input_state->controller.pressed;
    if (buttons & PAD_TRIANGLE) {
        begin_town_player_jump(action_state, position, sprite);
        return;
    }
    if (buttons & PAD_CROSS) {
        action_result = select_adjacent_source_entry(action_state, &town_actor_control.collider);
        if (action_result != ADJACENT_NONE) {
            if (action_result == ADJACENT_OVERHEAD) {
                begin_town_player_carry(action_state, position, sprite);
                return;
            }
            begin_town_player_pickup(action_state, position, sprite);
            return;
        }
        if (test_resident_bitmap_bit(F_t_attack_enable) != 0) {
            begin_town_attack_wind_up(action_state, position, sprite);
            return;
        }
        return;
    }
    action_result = select_entry_by_input_direction(&town_actor_control.collider);
    if (action_result != DIRECTION_ENTRY_NONE) {
        if (action_result == (DIRECTION_ENTRY_SCRIPT)) {
            store_input_angle(action_state);
            save_player_pose_and_schedule_mode_dispatch(action_state, (position), sprite);
            action_state->carried_object = NULL;
            run_town_object_script(town_actor_control.collider.head.selected);
            return;
        }
        init_movement_action(action_state, position, sprite);
        return;
    }
    buttons = input_state->controller.held;
    if (!(buttons & PAD_CIRCLE)) {
        init_motion_action(action_state, position, sprite);
        store_input_angle(action_state);
        accelerate_toward_input_angle(position);
        return;
    }
    if (buttons & PAD_DIRECTIONS) {
        step_sound_timer = --action_state->step_sound_timer;
        play_periodic_sound(step_sound_timer, 8);
        store_input_angle(action_state);
        accelerate_toward_input_angle(position);
        return;
    }
    speed = estimate_vector_length(position->velocity_x.v, position->velocity_y.v);
    if (speed > 0xFFFFF) {
        start_player_slowing_to_stop(action_state, position, sprite);
        return;
    }
    start_player_standing(action_state, position, sprite);
}
