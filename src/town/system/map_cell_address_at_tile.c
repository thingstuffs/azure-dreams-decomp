#include "common.h"
#include "shared/game_work.h"
#include "town.h"

/* Return the map cell at the masked tile coordinates. */
s16 *map_cell_address_at_tile(s32 tile_x, s32 tile_y)
{
    GameWork *work = &g_game_work;
    MapGrid *map = &work->map;
    s16 *cells;
    s16 cell_index;

    cell_index = (s16)(((u16)map->maskX & tile_x)
        + ((s16)((u16)map->maskY & tile_y) << map->shiftX));
    cells = work->map.cells;
    return cells + cell_index;
}
