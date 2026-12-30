#include "town/person.h"
#include "town/person/object_setup.h"
#include "town/person/object.h"

/* Interpolate toward the saved coordinates, then snap and restore heading on expiry. */
void interpolate_person_to_saved_position(TownObjectRecord *object, ObjectPosition *position,
                                          SpriteFrameState *sprite) {
    position->z.w.i = get_clamped_transform_coordinate(position);
    if (--object->timer <= 0) {
        position->x.w.i = object->origin_x;
        position->y.w.i = object->origin_y;
        object->heading = object->origin_heading;
        reset_person_animation_and_script_handler(object, position, sprite);
        return;
    }

    position->x.w.i += (object->origin_x - position->x.w.i) / object->timer;
    position->y.w.i += (object->origin_y - position->y.w.i) / object->timer;
}
