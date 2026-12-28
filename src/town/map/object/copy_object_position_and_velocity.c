#include "common.h"
#include "shared/entity.h"
#include "town/map/object.h"


/* Copies the X, Y and Z position and velocity from the source to the destination. */
void copy_object_position_and_velocity(ObjectPosition *destination, ObjectPosition *source) {
    destination->x.v = source->x.v;
    destination->y.v = source->y.v;
    destination->z.v = source->z.v;
    destination->velocity_x.v = source->velocity_x.v;
    destination->velocity_y.v = source->velocity_y.v;
    destination->velocity_z.v = source->velocity_z.v;
}
