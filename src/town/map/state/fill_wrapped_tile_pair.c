#include "town/map/yorozu_props.h"
#include "common.h"
#include "shared/game_work.h"
#include "town/map/state.h"

/* Writes two map cells side by side: pair pair_index in mode 2; else pair 3 when pair_index is 0, and nothing
 * otherwise. */
void fill_wrapped_tile_pair(s16 start_x, s16 start_y, s16 mode, s16 pair_index) {
    u16 tile_pairs[4][2] = { { 77, 78 }, { 99, 98 }, { 121, 120 }, { 75, 76 } };
    s32 height = 1;
    GameWork *work;
    MapGrid *map;
    u16 *cells;
    s32 x;

    work = &g_game_work;
    map = &work->map;
    cells = work->map.cells;
    if (mode != TILE_PAIR_BY_HOME) {
        if (pair_index != HOME_LAYOUT_ORIGINAL) {
            return;
        }
        pair_index = TILE_PAIR_FIXED_INDEX;
    }
    for (x = start_x; x < start_x + 2; x++) {
        s32 y;

        for (y = start_y; y < start_y + height; y++) {
            s16 index = (x & map->maskX) + ((y & map->maskY) << map->shiftX);

            cells[index] = tile_pairs[pair_index][x - start_x];
        }
    }
}
