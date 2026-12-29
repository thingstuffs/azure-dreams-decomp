#include "common.h"
#include "town/map/variant_data.h"
#include "town/player/position.h"
#include "town/data.h"

/* Expands fixed-point bounds to include the inset rectangle. */
void expand_bounds_to_inset_rectangle(s32 *bounds, TownRectangle *rect) {
    s32 left;
    s32 top;
    s32 right;
    s32 bottom;

    left = (s16)rect->origin_x + rect->x_offset;
    top = (s16)rect->origin_y + rect->y_offset;
    right = left + rect->width;
    bottom = top + rect->height;
    top <<= 16;
    right <<= 16;
    bottom <<= 16;
    left = (left << 16) + 0x1FFFFF;
    top += 0x1FFFFF;
    right += -0x200000;
    bottom += -0x140000;
    if (left < bounds[PLAYER_RECT_MIN_X]) {
        bounds[PLAYER_RECT_MIN_X] = left;
    }
    if (top < bounds[PLAYER_RECT_MIN_Y]) {
        bounds[PLAYER_RECT_MIN_Y] = top;
    }
    if (bounds[PLAYER_RECT_MAX_X] < right) {
        bounds[PLAYER_RECT_MAX_X] = right;
    }
    if (bounds[PLAYER_RECT_MAX_Y] < bottom) {
        bounds[PLAYER_RECT_MAX_Y] = bottom;
    }
}
