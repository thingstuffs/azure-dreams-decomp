#include "common.h"
#include "shared/game_work.h"
#include "town/map/building_grid_g00638.h"
#include "town/map.h"

/* Set up the town map grid as 128 by 128 cells with its cells in town_tile_grid. */
void init_town_tile_grid_map(void)
{
    GameWork *base = &g_game_work;
    MapGrid *map = &base->map;
    s32 mask;
    s32 size;
    s32 shift_y;

    mask = TOWN_GRID_MASK;
    size = TOWN_GRID_SPAN;
    map->shiftX = TOWN_GRID_SHIFT;
    map->maskX = mask;
    map->spanX = size;
    shift_y = TOWN_GRID_SHIFT;
    map->shiftY = shift_y;
    map->maskY = mask;
    map->spanY = size;
    base->map.cells = town_tile_grid;
    no_op_building_callback(base, size, mask);
}
