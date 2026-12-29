#include "common.h"
#include "town/person/lookup_motion.h"
#include "town/person.h"
#include "town/person/motion.h"
#include "town/person/state_callbacks_api.h"

/* Bob Kewne in place and resume following if the idle count is below 100. If the timer goes negative, start turning
 * with a timer of 10 instead. */
void hover_kewne_follower_in_place(TownObjectRecord *object, ObjectPosition *coords) {
    if (object->work_90 < 100) {
        object->state_callback = move_person_toward_sample;
    }
    coords->x.w.i = ((u32)coords->velocity_x.v >> 16);
    coords->y.w.i = ((u32)coords->velocity_y.v >> 16);
    coords->z.w.i = ((u32)coords->velocity_z.v >> 16) + advance_person_sine_offset(object);
    object->timer--;
    if (object->timer < 0) {
        object->state_callback = turn_kewne_follower_by_steps;
        object->timer = 10;
    }
}
