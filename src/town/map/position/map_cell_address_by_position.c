#include "common.h"
#include "shared/game_work.h"
#include "dungeon/level/movement_limits.h"

/* Returns the address of the town map cell (a halfword) at the tile, with x and y wrapped by the map masks. */
static s16 *map_cell_address_at_tile(s32 tile_x, s32 tile_y) {
    GameWork *work = &g_game_work;
    MapGrid *map = &work->map;
    s16 *cells;
    s16 cell_index;

    cell_index = (map->maskX & tile_x) + ((s16)(map->maskY & tile_y) << map->shiftX);
    cells = work->map.cells;
    return cells + cell_index;
}

#include "town.h"

/* Returns the address of the map cell under world X, Y; one tile is 64 units, divided toward zero.
 */
s16 *town_map_mod_read_p(s16 world_x, s16 world_y) {
    s32 tile_x;
    s32 y;

    tile_x = world_x / TILE_SIZE;
    y = world_y;
    return map_cell_address_at_tile(tile_x, (y / TILE_SIZE));
}
