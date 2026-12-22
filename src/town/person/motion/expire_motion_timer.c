#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "town/person/motion.h"

/* Decrements the timer and changes the handler and motion value when it becomes negative. */
void expire_motion_timer(TownObjectRecord *object, ObjectPosition *motion) {
    object->timer--;
    if ((s16)object->timer < 0) {
        object->handler = &advance_motion_and_switch_handler;
        motion->velocity_z.v = -0xA0000;
    }
}
