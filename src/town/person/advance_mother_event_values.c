#include "common.h"
#include "shared/town_object.h"


#include "town/person/object_setup.h"
#include "town/person.h"
#include "town/person/object.h"


/* Advances two values toward their targets and finalizes when the countdown expires. */
void advance_mother_event_values(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 steps_left;

    steps_left = --object->timer;
    if ((s16) steps_left <= 0) {
        apply_object_setup_and_update(object, position, sprite);
        position->x.w.i = object->origin_x;
        position->y.w.i = object->origin_y;
        return;
    }
    position->x.w.i = (position->x.w.i + ((s32) ((s16) ((u16)object->origin_x)
        - position->x.w.i) / (s16) steps_left));
    position->y.w.i = ((u16) position->y.w.i + ((s32) (object->origin_y
        - position->y.w.i) /  object->timer));
}
