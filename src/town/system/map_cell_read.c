/* Map cell read and its file-private helper. */
#include "common.h"
#include "shared/game_work.h"

/*
 * Wraps X/Y with the map masks, combines them using the row shift, and returns the cell at the
 * signed low-halfword tile index of the cell data.
 */
static s16 *map_cell_address_at_tile(s32 tile_x, s32 tile_y)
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

/* Include the public prototypes after the file-private definition to keep its internal linkage. */
#include "town.h"

/*
 * Divides signed world X/Y by 64 with truncation toward zero and returns the map cell at the
 * resulting tile coordinates (map_cell_address_at_tile).
 */
s16 *town_map_mod_read_p(s16 world_x, s16 world_y) {
    s32 tile_x;
    s32 tile_y;

    tile_x = (s16)world_x;
    if (tile_x < 0) {
        tile_x += 0x3F;
    }
    tile_y = (s16)world_y;
    tile_x >>= 6;
    return map_cell_address_at_tile(tile_x, (tile_y / 64));
}
