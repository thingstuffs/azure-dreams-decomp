#include "common.h"
#include "shared/town_object.h"


#include "town/person/object_setup.h"
#include "town/person.h"
#include "town/person/object.h"


/* Advances the person evenly toward its origin; when the countdown expires, applies the normal setup and puts it
 * there. */
void move_person_back_to_origin(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 steps_left;

    steps_left = --object->timer;
    if (steps_left <= 0) {
        reset_person_animation_and_script_handler(object, position, sprite);
        position->x.w.i = object->origin_x;
        position->y.w.i = object->origin_y;
        return;
    }
    position->x.w.i += (object->origin_x - position->x.w.i) / steps_left;
    position->y.w.i += (object->origin_y - position->y.w.i) / object->timer;
}
