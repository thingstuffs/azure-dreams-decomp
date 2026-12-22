#include "common.h"
#include "town/map/animation.h"
#include "town/map.h"

/* Copy the integer part of each 16.16 position component to a projection vertex. */
void copy_position_integer_parts(SVECTOR *destination, const ObjectPosition *position) {
    destination->vx = position->x.w.i;
    destination->vy = position->y.w.i;
    destination->vz = position->z.w.i;
}
