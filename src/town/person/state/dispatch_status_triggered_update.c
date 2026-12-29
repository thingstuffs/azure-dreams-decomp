#include "common.h"
#include "town/person/state_updates.h"
#include "shared/sprite_frame_state.h"



#include "town/person/object_setup.h"
#include "town/person/state.h"
#include "town/person/object.h"
/* When the animation loops or ends, restore the normal animation and script handler and clear the slot's active
 * flag. */
void dispatch_status_triggered_update(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    if (sprite->flags & SPRITE_ANIM_DONE) {
        reset_person_animation_and_script_handler(object, position, sprite);
    }
}
