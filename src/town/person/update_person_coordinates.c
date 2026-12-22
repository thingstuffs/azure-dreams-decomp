#include "common.h"
#include "town/person/lookup_motion.h"
#include "town/person.h"
#include "town/person/motion.h"
#include "town/person/state_callbacks_api.h"

/* Updates coordinates and selects the state handler based on the threshold and timer. */
void update_person_coordinates(TownObjectRecord *object, ObjectPosition *coords) {
    u16 timer;

    if (object->unk_90 < 100) {
        object->state_callback = move_person_toward_sample;
    }
    coords->x.w.i = ((u32)coords->velocity_x.v >> 16);
    coords->y.w.i = ((u32)coords->velocity_y.v >> 16);
    coords->z.w.i = ((u32)coords->velocity_z.v >> 16) + advance_person_sine_offset(object);
    object->timer--;
    if ((s16)object->timer < 0) {
        object->state_callback = advance_person_state_value;
        object->timer = 10;
    }
}
