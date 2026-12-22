#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "town/person.h"


/* Decrement the countdown, setting completion flags on expiry or advancing the position. */
#include "town/person/timed_actor_motion_g00677.h"

void slide_until_countdown_expires(TownObjectRecord *object, ObjectPosition *position) {
    u16 countdown;

    countdown = object->timer - 1;
    object->timer = countdown;
    if ((s16)countdown < 0) {
        NODE_MARK_REMOVE(object);
    } else {
        position->x.v += 0xFFEAAAAB;
    }
}
