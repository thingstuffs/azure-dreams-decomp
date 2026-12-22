/* ground input fallback. */
#include "town/player/ground_input_fallback_g00532.h"
#include "town/player.h"
#include "town/player/position.h"
#include "shared/pad_state.h"
#include "dungeon/actor/object/initialize_action_object_type_three.h"

/* Update the actor against ground height, then dispatch input actions. */
void update_actor_ground_and_input(TownPlayerRecord *controller, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 ground_height;
    GameWork *input_state = &g_game_work;

    resolve_collision_axis_order(position);
    apply_velocity_friction(position);
    ground_height = query_capped_surface_height(position, &position_query_scratch);
    if ((ground_height - position->z.w.i) >= 4) {
        if (town_actor_control.collider.pending_flags[1] == 0) {
            initialize_action_object(controller, position, sprite);
            return;
        }
    } else {
        if (town_actor_control.collider.pending_flags[1] == 0) {
            set_height_and_slope_velocity(position, ground_height, &position_query_scratch);
        }
    }
    if (input_state->pressed_buttons & PAD_TRIANGLE) {
        initialize_actor_action_state(controller, position, sprite);
        return;
    }
    if (input_state->buttons & PAD_DIRECTIONS) {
        store_input_angle(controller);
    }
}

/* Updates the value and dispatches follow-up handling if it remains unchanged. */
void update_and_fallback_on_input(TownPlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite) {
    void *previous_action;
    GameWork *state = &g_game_work;

    previous_action = player->action_callback;
    update_actor_ground_and_input(player, (motion), sprite);

    if (previous_action == player->action_callback) {
        if (!(state->buttons & PAD_CIRCLE)) {
            initialize_scene_action_record(player, motion, sprite);
            return;
        }

        if ((motion->velocity_x.v == 0) &&
            (motion->velocity_y.v == 0)) {
            init_input_action_fallback(player, motion, sprite);
        }
    }
}

/* Calls initialize_scene_action_record if update_actor_ground_and_input leaves the value unchanged and flag 0x20 is clear. */
void update_input_and_fallback_action(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    GameWork *state;
    void *old_action;

    state = &g_game_work;
    old_action = player->action_callback;
    update_actor_ground_and_input(player, (position), sprite);
    if ((old_action == player->action_callback) && !(state->buttons & PAD_CIRCLE)) {
        initialize_scene_action_record(player, position, sprite);
    }
}
