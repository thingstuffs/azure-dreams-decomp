#include "common.h"
#include "shared/town_object.h"




#include "town/person/object_setup.h"
#include "town/person.h"
#include "town/person/object.h"
/* Counts the timer down; when it has run out, turns the object back to origin_heading and calls
 * reset_person_animation_and_script_handler. */
void restore_heading_when_timer_ends(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    object->timer--;
    if (object->timer <= 0) {
        object->heading = object->origin_heading;
        reset_person_animation_and_script_handler(object, position, sprite);
    }
}
