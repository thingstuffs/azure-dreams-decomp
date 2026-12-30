#include "common.h"
#include "shared/game_work.h"
#include "dungeon/menu.h"
#include "dungeon/level.h"
#include "dungeon/level/generation_cell.h"
#include "dungeon/level/floor_flags.h"

/* Create a marker for each interior cell with face index 3, scanning coordinates 1 through 62 on both axes. */
void redraw_map_cell_markers(void) {
    DungeonGenerationCell *mapPtr;
    MapGrid *grid;
    s32 x;
    s32 y;
    s32 marker_index;

    mapPtr = g_game_work.map.cells;
    grid = &g_game_work.map;
    begin_map_marker_draw();
    marker_index = 0;
    y = 1;
    do {
        for (x = 1; x < DUNGEON_INTERIOR_END; x++) {
            if (mapPtr[x + (y << grid->shiftX)].kind == CELL_KIND_BLOCK) {
                create_map_marker(x, y, COLOR_NEUTRAL, FLOOR_CELLS_VISIBLE, marker_index);
                marker_index += 1;
            }
        }
        y += 1;
    } while (y < DUNGEON_INTERIOR_END);
}
