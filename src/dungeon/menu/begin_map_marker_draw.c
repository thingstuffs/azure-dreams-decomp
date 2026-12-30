#include "dungeon/level/floor_flags.h"
#include "common.h"
#include "shared/dungeon_floor.h"

#include "dungeon/effect/screen.h"

/* Clear the 32x32 marker area, draw the ellipse and hold the map view open. */
#include "dungeon/menu.h"

void begin_map_marker_draw(void) {
    GpuRectBuffer rect;

    rect.words[0] = RECT_WORD(832, 256);
    rect.words[1] = RECT_WORD(32, 32);
    draw_textured_ellipse(&map_marker_ellipse_parameters, &rect, ELLIPSE_CLEAR_RECT, ELLIPSE_OPAQUE);
    dungeon_floor_flags |= FLOOR_MAP_VIEW_HOLD;
}
