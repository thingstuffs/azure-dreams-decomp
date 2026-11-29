#include "town/player/direction_entry_status_g00538.h"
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
extern void initialize_scene_action_record(void *action_state, void *actor, s32 context); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */
extern void init_unchanged_action_fallback(void *action_state, void *actor, s32 context);
extern void initialize_actor_action_state(void *action_state, void *actor, struct SpriteFrameState *);
extern void initialize_actor_movement_interaction_action(void *action_state, void *actor,void *context);
extern void play_periodic_sound(s32 count, s32 interval);
extern void store_input_angle(void *record_arg);
extern void accelerate_toward_input_angle(ObjectPosition *context); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */
extern void set_height_and_slope_velocity(ObjectPosition *obj, s32 base_value, struct TownVec **vec_ptr);
extern s32 select_adjacent_source_entry(void *action_state, MovingCollider *collider);
extern void spawn_directional_effects(ObjectPosition *actor, s32 value);
/* Updates the actor and dispatches town actions from input and interaction state. */
void update_actor_input_and_interaction(void *action_state, ObjectPosition *actor, SpriteFrameState *sprite)
{
    GameWork *input_state = &g_game_work;
    register s32 saved_context;
    s32 *map_work;
    s16 sampled_height;
    u16 timer;
    s32 buttons;
    s32 action_result;
    resolve_collision_axis_order(actor);
    step_perpendicular_to_input(actor);
    map_work = &position_query_scratch;
    sampled_height = query_capped_surface_height(actor, map_work);
    if ((sampled_height - actor->z.w.i) >= 4) {
        if (town_actor_control.collider.pending_flags[1] == 0) {
            initialize_action_object(action_state, actor, sprite);
            return;
        }
    }
    else
        if (town_actor_control.collider.pending_flags[1] == 0) {
            set_height_and_slope_velocity(actor, sampled_height, map_work);
        }
    timer = (*((u16 *) (((u8 *) action_state) + 0xA))) - 1;
    *((u16 *) (((u8 *) action_state) + 0xA)) = timer;
    if (((s16) timer) <= 0) {
        timer = scale_random_by_limit(4) + 6;
        *((u16 *) (((u8 *) action_state) + 0xA)) = timer;
        spawn_directional_effects(actor, ((u16) scale_random_by_limit(2)) + 2);
    }
    buttons = input_state->pressed_buttons;
    if (buttons & 0x10) {
        initialize_actor_action_state(action_state, actor, sprite);
        return;
    }
    if (buttons & 0x40) {
        action_result = select_adjacent_source_entry(action_state, &town_actor_control.collider);
        if (action_result != 0) {
            if (action_result == 2) {
                initialize_actor_movement_interaction_action(action_state, actor, sprite);
                return;
            }
            initialize_action_object_with_counter(action_state, actor, sprite);
            return;
        }
        if (test_resident_bitmap_bit(F_t_attack_enable) != 0) {
            init_threshold_countdown_action(action_state, actor, sprite);
            return;
        }
        return;
    }
    action_result = select_entry_by_input_direction(&town_actor_control.collider);
    if (action_result != 0) {
        if (action_result == (-1)) {
            store_input_angle(action_state);
            initialize_record_and_select_active_data(action_state, (actor), sprite);
            *((s32 *) (((u8 *) action_state) + 0x2C)) = 0;
            /* The selected collider owns the resource fields read by submission. */
            submit_object_resource_data((Object *)town_actor_control.collider.head.selected);
            return;
        }
        init_movement_action(action_state, actor, sprite);
        return;
    }
    buttons = input_state->buttons;
    if (!(buttons & 0x20)) {
        initialize_motion_action(action_state, actor, sprite);
        store_input_angle(action_state);
        accelerate_toward_input_angle(actor);
        return;
    }
    if (buttons & 0xF000) {
        timer = (*((u16 *) (((u8 *) action_state) + 0x3E))) - 1;
        *((u16 *) (((u8 *) action_state) + 0x3E)) = timer;
        play_periodic_sound((s16) timer, 8);
        store_input_angle(action_state);
        accelerate_toward_input_angle(actor);
        return;
    }
    action_result = estimate_vector_length(actor->velocity_x.v, actor->velocity_y.v);
    if (action_result > 0xFFFFF) {
        init_unchanged_action_fallback(action_state, actor, (s32)sprite);
        return;
    }
    initialize_scene_action_record(action_state, actor, (s32)sprite);
}
