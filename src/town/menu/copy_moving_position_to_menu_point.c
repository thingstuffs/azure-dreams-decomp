#include "common.h"
#include "shared/entity.h"
#include "town/menu/line_effects.h"

/* Copies the integer halves of a 16.16 position into a vertex for the GTE projection. */
void copy_moving_position_to_menu_point(SVECTOR *dst, ObjectPosition *position) {
    dst->vx = position->x.w.i;
    dst->vy = position->y.w.i;
    dst->vz = position->z.w.i;
}
