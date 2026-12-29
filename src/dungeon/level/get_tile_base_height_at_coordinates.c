#include "shared/dungeon_height_query.h"
#include "common.h"
#include "shared/game_work.h"
#include "dungeon/level.h"
#include "dungeon/level/generation_cell.h"
#include "shared/scratchpad.h"


// Return the negated height offset of the map cell at the coordinates, or 0x400 if the cell has no faces.
s32 get_tile_base_height_at_coordinates(u16 x, u16 y) {
    GameWork *game_work = &g_game_work;
    u32 cellIndex;
    DungeonGenerationCell *cells = game_work->map.cells;

    cellIndex = ((y >> TILE_SHIFT) << game_work->map.shiftX) & 0xFFFF;
    cellIndex += x >> TILE_SHIFT;
    if (cells[cellIndex].kind != CELL_KIND_EMPTY) {
        return (s16) (0 - cells[cellIndex].height);
    }
    return TERRAIN_NO_SURFACE;
}
