#include "common.h"
#include "m2c_compat.h"
#include "town/player.h"
#include "shared/sprite_frame_state.h"

/* extern */


/* Updates the object and decrements its countdown if its state is unchanged. */
void update_countdown_and_fallback(TownPlayerRecord *object, ObjectPosition *context, SpriteFrameState *sprite) {
    void *previous_state;
    u16 countdown;

    previous_state = object->action_callback;
    dispatch_actor_interaction_actions(object, context, sprite);
    if (previous_state == object->action_callback) {
        countdown = object->timer - 1;
        object->timer = countdown;
        if ((countdown << 0x10) <= 0) {
            initialize_scene_action_record(object, context, sprite);
        }
    }
}
