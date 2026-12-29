#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person/state.h"

/* When either animation completion bit is set, reinstall the script motion handler and clear the slot's active flag. */
void restore_handler_when_animation_done(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    if (sprite->flags & SPRITE_ANIM_DONE) {
        install_object_handler_and_clear_slot_flag(object, position, sprite);
    }
}
