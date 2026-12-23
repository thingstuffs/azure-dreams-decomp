#include "modules/town_map_props.h"
#include "common.h"
#include "shared/game_work.h"
#include "town/map/state.h"


/* Writes a selected pair of 16-bit values to adjacent positions in the wrapped buffer. */
void fill_wrapped_tile_pair(s16 start_x, s16 start_y, s16 mode, s16 pair_index) {
    u16 tile_pairs[4][2];
    s32 height;
    GameWork *work;
    MapGrid *map;
    u16 *cells;
    s32 x;
    s32 y;

    memcpy(tile_pairs, wrapped_map_tile_pairs, sizeof(tile_pairs));
    work = &g_game_work;
    map = &work->map;
    cells = work->map.cells;
    height = 1;
    if (mode != 2) {
        if (pair_index != 0) {
            return;
        }
        pair_index = 3;
    }
    for (x = start_x; x < start_x + 2; x++) {
        for (y = start_y; y < start_y + height; y++) {
            cells[(s16)((x & map->maskX) + ((y & map->maskY) << map->shiftX))] = tile_pairs[pair_index][x - start_x];
        }
    }
}
