#include "common.h"
#include "shared/entity.h"
#include "town/menu/line_effects.h"

/* Copies the integer halves of a 16.16 position into a vertex for the GTE projection. */
void copy_moving_position_to_menu_point(SVECTOR *dst, Fixed1616 position[3]) {
    dst->vx = position[0].w.i;
    dst->vy = position[1].w.i;
    dst->vz = position[2].w.i;
}
