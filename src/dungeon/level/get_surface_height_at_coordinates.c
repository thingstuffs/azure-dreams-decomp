#include "shared/dungeon_height_query.h"
#include "common.h"
#include "shared/game_work.h"
#include "dungeon/level.h"


// Return the negated value of an occupied grid entry at the coordinates, or 0x400.
s32 get_tile_base_height_at_coordinates(u16 x, u16 y) {
    GameWork *gridState = &g_game_work;
    u32 cellIndex;
    TerrainMapCell *cells = gridState->map.cells;

    cellIndex = ((y >> TILE_SHIFT) << gridState->map.shiftX) & 0xFFFF;
    cellIndex += x >> TILE_SHIFT;
    if (cells[cellIndex].face_index != 0) {
        return (s16) (0 - cells[cellIndex].height_offset);
    }
    return 0x400;
}
