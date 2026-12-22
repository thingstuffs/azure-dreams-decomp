#include "common.h"
#include "town/person/state_updates.h"
#include "shared/sprite_frame_state.h"



#include "town/person/object_setup.h"
#include "town/person/state.h"
#include "town/person/object.h"
/* Calls the handler when either monitored status flag is set. */
void dispatch_status_triggered_update(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *status) {
    if (status->flags & SPRITE_ANIM_DONE) {
        apply_object_setup_and_update(object, position, status);
    }
}
