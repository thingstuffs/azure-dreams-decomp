/* ground input fallback. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800938A0. */
#include "town/player/ground_input_fallback_g00532.h"
#include "town/player.h"
#include "town/player/position.h"
#include "dungeon/actor/object/initialize_action_object_type_three.h"

/* Update the actor against ground height, then dispatch input actions. */
void update_actor_ground_and_input(TownPlayerRecord *controller, ObjectPosition *actor, SpriteFrameState *sprite) {
    s16 ground_height;
    GameWork *input_state = &g_game_work;

    resolve_collision_axis_order(actor);
    apply_velocity_friction(actor);
    ground_height = query_capped_surface_height(actor, &position_query_scratch);
    if ((ground_height - actor->z.w.i) >= 4) {
        if (town_actor_control.collider.pending_flags[1] == 0) {
            initialize_action_object(controller, actor, sprite);
            return;
        }
    } else {
        if (town_actor_control.collider.pending_flags[1] == 0) {
            set_height_and_slope_velocity(actor, ground_height, &position_query_scratch);
        }
    }
    if ((input_state->pressed_buttons) & 0x10) {
        initialize_actor_action_state(controller, actor, sprite);
        return;
    }
    if (input_state->buttons & 0xF000) {
        store_input_angle(controller);
    }
}

/* Updates the value and dispatches follow-up handling if it remains unchanged. */
void update_and_fallback_on_input(TownPlayerRecord *value, ObjectPosition *context, SpriteFrameState *sprite) {
    SpriteFrameState *saved_sprite;   /* Required for the retail saved-register set and frame layout. */
    void *previous_action;
    GameWork *state = &g_game_work;

    previous_action = value->action_callback;
    update_actor_ground_and_input(value, (context), sprite);

    if (previous_action == value->action_callback) {
        saved_sprite = sprite;
        if (!(state->buttons & 0x20)) {
            initialize_scene_action_record(value, context, saved_sprite);
            return;
        }

        if ((context->velocity_x.v == 0) &&
            (context->velocity_y.v == 0)) {
            init_input_action_fallback(value, context, saved_sprite);
        }
    }
}

/* Calls initialize_scene_action_record if update_actor_ground_and_input leaves the value unchanged and flag 0x20 is clear. */
void update_input_and_fallback_action(TownPlayerRecord *value, ObjectPosition *position, SpriteFrameState *sprite) {
    GameWork *state;
    void *old_action;

    state = &g_game_work;
    old_action = value->action_callback;
    update_actor_ground_and_input(value, (position), sprite);
    if ((old_action == value->action_callback) && !(state->buttons & 0x20)) {
        initialize_scene_action_record(value, position, sprite);
    }
}
