#include "shared/town_handler.h"
#include "town/player/state.h"
#include "shared/position_query.h"
struct TownPlayerRecord;
#include "common.h"
#include "town/scene/collision.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "shared/town_object.h"
#include "town/player/coordinates.h"
#include "town/player.h"
#include "town/player/position.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/object/initialize_action_object_type_three.h"
#include "shared/pad_state.h"

/* Update the entity and dispatch its next action from the sampled value, countdown, and global state. */
void update_actor_with_interaction_state(TownPlayerRecord *controller, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 sampled_value;
    u16 countdown;
    GameWork *state = &g_game_work;
    struct TownVec **samples;

    resolve_collision_axis_order(position);
    apply_velocity_friction(position);
    samples = &position_query_scratch;
    sampled_value = query_capped_surface_height(position, samples);
    if ((sampled_value - position->z.w.i) >= 4) {
        if (town_actor_control.collider.pending_flags[1] == 0) {
            initialize_action_object(controller, position, sprite);
            return;
        }
    } else if (town_actor_control.collider.pending_flags[1] == 0) {
        set_height_and_slope_velocity(position, sampled_value, samples);
    }
    countdown = ((u16)controller->timer) - 1;
    controller->timer = countdown;
    if ((s16)countdown < 0) {
        if (town_actor_control.collider.head.selected != NULL) {
            if (town_actor_control.collider.head.selected->mode == 2) {
                initialize_scene_action_record(controller, position, sprite);
                return;
            }
        }
        initialize_actor_movement_interaction_action(controller, position, sprite);
        return;
    }
    if (state->pressed_buttons & PAD_TRIANGLE) {
        initialize_actor_action_state(controller, position, sprite);
    }
}
