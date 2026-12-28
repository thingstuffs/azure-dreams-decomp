#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "town/person/motion.h"

/* Decrements the timer and changes the handler and motion value when it becomes negative. */
void start_jump_after_delay(TownObjectRecord *object, ObjectPosition *motion) {
    object->timer--;
    if (object->timer < 0) {
        object->handler = &rise_person_until_jump_apex;
        motion->velocity_z.v = WORLD_UNITS(-10);
    }
}
