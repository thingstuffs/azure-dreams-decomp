/* Advance town actor countdowns and invoke their completion handlers. */

#include "common.h"
#include "town/person/state.h"
#include "town/system/object_hooks.h"
#include "shared/town_object.h"




#include "town/person/object_setup.h"
#include "town/person/object.h"
#include "town/system.h"
/* Decrement the countdown and call apply_object_setup_and_update when it reaches zero or becomes negative. */
void run_setup_on_timer_expiry(TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite) {
    object->timer--;
    if (object->timer <= 0) {
        apply_object_setup_and_update(object, position, sprite);
    }
}




/* Decrements the timer and calls the handler when its signed value is nonpositive. */
void install_handler_on_timer_expiry(TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite) {
    object->timer--;
    if (object->timer <= 0) {
        install_object_handler_and_clear_slot_flag(object, position, sprite);
    }
}
