#include "town/person.h"

#include "town/person/object_setup.h"
#include "town/person/object.h"

/* Clamp height, advance the timer, and move two units along Y until expiry. */
void step_person_y_down(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    position->z.w.i = get_clamped_transform_coordinate(position);
    object->timer--;
    if (object->timer < 0) {
        reset_person_animation_and_script_handler(object, position, sprite);
    } else {
        position->y.v -= WORLD_UNITS(2);
    }
}
