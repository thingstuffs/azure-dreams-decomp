#include "common.h"
#include "sdk/libgte_matrix.h"
#include "town/menu.h"

/* Copies three 16-bit fields from source to destination. */
void copy_menu_point(SVECTOR *dst, const SVECTOR *src) {
    dst->vx = src->vx;
    dst->vy = src->vy;
    dst->vz = src->vz;
}
