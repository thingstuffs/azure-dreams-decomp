#include "common.h"
#include "shared/entity.h"
#include "town/menu/line_effects.h"

/* Copies the integer halves of a 16.16 position into a vertex for the GTE projection. */
void copy_moving_position_to_menu_point(SVECTOR *dst, ObjectPosition *src) {
    dst->vx = src->x.w.i;
    dst->vy = src->y.w.i;
    dst->vz = src->z.w.i;
}
