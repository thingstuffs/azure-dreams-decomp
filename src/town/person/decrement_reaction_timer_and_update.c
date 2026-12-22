#include "common.h"
#include "shared/town_object.h"



#include "town/person/object_setup.h"
#include "town/person.h"
#include "town/person/object.h"
/* Decrement the object countdown and call apply_object_setup_and_update when it expires. */
void decrement_reaction_timer_and_update(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    object->timer--;
    if ((s16)object->timer <= 0) {
        apply_object_setup_and_update(object, position, sprite);
    }
}
