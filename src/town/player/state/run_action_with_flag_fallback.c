#include "common.h"
#include "m2c_compat.h"
#include "shared/sprite_frame_state.h"
#include "town/player.h"
#include "town/player/state.h"

/* extern */

   /* arg2 in run_action_with_flag_fallback */

/* Run the fallback handler if the value stays unchanged and either 0x6000 flag is set. */
void run_action_with_flag_fallback(TownPlayerRecord *value, ObjectPosition *context, SpriteFrameState *sprite) {
    void *previous_action;

    previous_action = value->action_callback;
    dispatch_actor_interaction_actions(value, context, sprite);
    if ((previous_action == value->action_callback) && (sprite->flags & 0x6000)) {
        initialize_scene_action_record(value, context, sprite);
    }
}
