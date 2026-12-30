#include "common.h"
#include "shared/town_object.h"

#include "town/person/object_setup.h"
#include "town/person.h"
#include "town/person/object.h"
/* Decrement the countdown and call reset_person_animation_and_script_handler when it reaches zero or becomes negative. */
void decrement_mother_event_timer_and_update(TownObjectRecord *object, ObjectPosition *position,
                                             SpriteFrameState *sprite) {
    object->timer--;
    if (object->timer <= 0) {
        reset_person_animation_and_script_handler(object, position, sprite);
    }
}
