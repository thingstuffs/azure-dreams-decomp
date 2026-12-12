#include "common.h"
#include "shared/game_work.h"
#include "dungeon/menu.h"
#include "dungeon/level.h"

extern void create_map_marker(s16 x, s16 y, s32 color, s32 size, s32 count);

/* Redraw the minimap: plot one marker for every type-3 cell of the floor grid. */
void redraw_map_cell_markers(void) {
    TerrainMapCell *mapPtr;
    MapGrid *grid;
    s32 x;
    s32 y;
    s32 count;

    mapPtr = g_game_work.map.cells;
    grid = &g_game_work.map;
    begin_map_marker_draw();
    count = 0;
    y = 1;
    do {
        x = 1;
        do {
            if (mapPtr[x + (y << grid->shiftX)].face_index == 3) {
                create_map_marker(x, y, 0x808080, 0x10, count);
                count += 1;
            }
            x += 1;
        } while (x < 0x3F);
        y += 1;
    } while (y < 0x3F);
}
