#include "common.h"
#include "shared/town_object.h"




#include "town/person/object_setup.h"
#include "town/person.h"
#include "town/person/object.h"
/* Decrement the countdown, then restore unk_72 from unk_6E and call apply_object_setup_and_update when it expires. */
void restore_heading_when_timer_ends(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    object->timer--;
    if ((s16)object->timer <= 0) {
        object->heading = object->origin_heading;
        apply_object_setup_and_update(object, position, sprite);
    }
}
