#include "modules/town_map_props.h"
#include "common.h"
#include "shared/game_work.h"
#include "town/map.h"


/* Fill the wrapped 4 by 4 region one column at a time, numbering cells from 1 to 16 across rows. */
void fill_wrapped_four_by_four_grid(s32 start_x, s16 start_y, s16 unused_value) {
    s16 cell_value;
    s32 y;
    s32 x;
    s32 end_x;
    s32 wrapped_y;
    s32 origin_x;
    s32 x_limit;
    GameWork *game_work;
    MapGrid *grid;
    u16 *cells;

    x = (s16)start_x;
    game_work = &g_game_work;
    grid = &game_work->map;
    cells = game_work->map.cells;
    origin_x = start_x;
    end_x = x + 4;
    if (x < end_x) {
        do {
            y = start_y;
            x_limit = end_x;
            while (y < (start_y + 4)) {
                cell_value = (x - origin_x) + 1;
                wrapped_y = y & grid->maskY;
                cell_value += (y - start_y) * 4;
                y += 1;
                cells[(s16)((grid->maskX & x) + (wrapped_y << grid->shiftX))] = cell_value;
            }
            x += 1;
        } while (x < x_limit);
    }
}
