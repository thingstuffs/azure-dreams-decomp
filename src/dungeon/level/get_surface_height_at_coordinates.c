#include "shared/dungeon_height_query.h"
#include "common.h"
#include "shared/game_work.h"
#include "dungeon/level.h"


// Return the negated value of an occupied grid entry at the coordinates, or 0x400.
s32 get_surface_height_at_coordinates(s32 xCoord, s32 yCoord) {
    GameWork *gridState = &g_game_work;
    u32 cellIndex;
    TerrainMapCell *cellEntry;

    cellIndex = (((u32) (yCoord & 0xFFFF) >> 6) << gridState->map.shiftX) & 0xFFFF;
    cellIndex += (u32) (xCoord & 0xFFFF) >> 6;
    cellEntry = (TerrainMapCell *) ((u32) (cellIndex * 6) + (unsigned long)gridState->map.cells);
    if (cellEntry->face_index != 0) {
        return (s16) (0 - cellEntry->height_offset);
    }
    return 0x400;
}
