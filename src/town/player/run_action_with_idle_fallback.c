#include "common.h"
#include "shared/entity.h"
#include "m2c_compat.h"
#include "town/player.h"
#include "shared/sprite_frame_state.h"

/* extern */

/* Runs the fallback if the value is unchanged and both state fields are zero. */
void run_action_with_idle_fallback(TownPlayerRecord *value, ObjectPosition *state, SpriteFrameState *sprite) {
    void *old_action;

    old_action = value->action_callback;
    dispatch_actor_interaction_actions(value, state, sprite);
    if ((old_action == value->action_callback) && (state->velocity_x.v == 0) && (state->velocity_y.v == 0)) {
        initialize_scene_action_record(value, state, sprite);
    }
}
