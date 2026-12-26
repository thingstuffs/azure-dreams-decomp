#include "dungeon/level/floor_flags.h"
#include "common.h"
#include "shared/dungeon_floor.h"


#include "dungeon/effect/screen.h"

/* Submit a fixed command and set the global activation flag. */
#include "dungeon/menu.h"

void begin_map_marker_draw(void) {
    GpuRectBuffer command;

    command.words[0] = RECT_WORD(0x340, 0x100);
    command.words[1] = RECT_WORD(0x20, 0x20);
    draw_textured_ellipse(&map_marker_ellipse_parameters, &command, 1, 0);
    dungeon_floor_flags |= FLOOR_MAP_VIEW_HOLD;
}
