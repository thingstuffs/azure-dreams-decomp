#include "shared/dungeon_height_query.h"
#include "common.h"
#include "shared/game_work.h"
#include "dungeon/level.h"


// Return the negated height offset of the map cell at the coordinates, or 0x400 if the cell has no faces.
s32 get_tile_base_height_at_coordinates(u16 x, u16 y) {
    GameWork *game_work = &g_game_work;
    u32 cellIndex;
    TerrainMapCell *cells = game_work->map.cells;

    cellIndex = ((y >> TILE_SHIFT) << game_work->map.shiftX) & 0xFFFF;
    cellIndex += x >> TILE_SHIFT;
    if (cells[cellIndex].face_index != 0) {
        return (s16) (0 - cells[cellIndex].height_offset);
    }
    return 0x400;
}
