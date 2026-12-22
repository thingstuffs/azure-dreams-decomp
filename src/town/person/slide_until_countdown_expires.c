#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "town/person.h"


/* Decrement the countdown, setting completion flags on expiry or advancing the position. */
#include "town/person/timed_actor_motion_g00677.h"

void slide_until_countdown_expires(TownObjectRecord *object, ObjectPosition *position) {
    object->timer--;
    if ((s16)object->timer < 0) {
        NODE_MARK_REMOVE(object);
    } else {
        position->x.v += -0x155555;
    }
}
