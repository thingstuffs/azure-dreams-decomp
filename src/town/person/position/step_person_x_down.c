#include "town/person.h"
#include "town/person/object.h"

void step_person_x_down(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite)
{
    position->z.w.i = get_clamped_transform_coordinate(position);
    object->timer--;
    if (object->timer < 0) {
        reset_person_animation_and_script_handler(object, position, sprite);
    } else {
        position->x.v -= WORLD_UNITS(2);
    }
}
