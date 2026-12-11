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


#ifndef NULL
#define NULL 0
#endif

extern void initialize_actor_action_state(struct TownPlayerRecord *object, ObjectPosition *state, struct SpriteFrameState *sprite);
void initialize_action_object(struct TownPlayerRecord *record, struct ObjectPosition *ptr, struct SpriteFrameState *sprite);
void initialize_actor_movement_interaction_action(struct TownPlayerRecord *record, ObjectPosition *ptr, void *ptr2);


/* Update the entity and dispatch its next action from the sampled value, countdown, and global state. */
void update_actor_with_interaction_state(TownPlayerRecord *controller, ObjectPosition *entity, SpriteFrameState *context) {
    s16 sampled_value;
    u16 countdown;
    GameWork *state = &g_game_work;
    struct TownVec **samples;

    resolve_collision_axis_order(entity);
    apply_velocity_friction(entity);
    samples = &position_query_scratch;
    sampled_value = query_capped_surface_height(entity, samples);
    if ((sampled_value - entity->z.w.i) >= 4) {
        if (town_actor_control.collider.pending_flags[1] == 0) {
            initialize_action_object(controller, entity, context);
            return;
        }
    } else if (town_actor_control.collider.pending_flags[1] == 0) {
        set_height_and_slope_velocity(entity, sampled_value, samples);
    }
    countdown = ((u16)controller->timer) - 1;
    controller->timer = countdown;
    if ((s16)countdown < 0) {
        if (town_actor_control.collider.head.selected != NULL) {
            if (town_actor_control.collider.head.selected->mode == 2) {
                initialize_scene_action_record(controller, entity, context);
                return;
            }
        }
        initialize_actor_movement_interaction_action(controller, entity, context);
        return;
    }
    if ((state->pressed_buttons) & 0x10) {
        initialize_actor_action_state(controller, entity, context);
    }
}
