#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person/state.h"

/* Calls the object handler when either monitored status flag is set. */
void dispatch_status_triggered_handler(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    if (sprite->flags & SPRITE_ANIM_DONE) {
        install_object_handler_and_clear_slot_flag(object, position, sprite);
    }
}
