#include "common.h"
#include "shared/game_work.h"
#include "town/map/building_grid_g00638.h"
#include "town/map.h"

/* Set up the town map grid as 128 by 128 cells with its cells in town_tile_grid. */
void init_town_tile_grid_map(void)
{
    GameWork *base = &g_game_work;
    MapGrid *map = &base->map;
    s32 limit;
    s32 size;
    s32 setting;

    limit = 0x7F;
    size = 0x2000;
    map->shiftX = 7;
    map->maskX = limit;
    map->spanX = size;
    setting = 7;
    map->shiftY = setting;
    map->maskY = limit;
    map->spanY = size;
    base->map.cells = town_tile_grid;
    no_op_building_callback(base, size, limit);
}
