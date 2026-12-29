#include "common.h"
#include "town/map.h"
#include "town/map/building_grid_g00638.h"
#include "shared/game_work.h"

/* Clears all entries in the 128-by-128 table. */
void clear_town_tile_grid(void) {
    s16 row;
    s16 column;

    for (row = 0; row < TOWN_GRID_SIDE; row++) {
        for (column = 0; column < TOWN_GRID_SIDE; column++) {
            town_tile_grid[(row * TOWN_GRID_SIDE) + column] = 0;
        }
    }
}
