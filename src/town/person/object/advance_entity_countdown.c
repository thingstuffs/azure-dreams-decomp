#include "common.h"
#include "shared/town_object.h"



#include "town/person/object_setup.h"
#include "town/person/object.h"
/* Decrement the countdown and call apply_object_setup_and_update when it reaches zero. */
void advance_entity_countdown(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    object->timer--;
    if ((s16)object->timer <= 0) {
        apply_object_setup_and_update(object, position, sprite);
    }
}
