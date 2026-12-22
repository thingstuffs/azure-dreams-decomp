#include "common.h"
#include "town/map.h"
#include "town/map/building_grid_g00638.h"

/* Clears all entries in the 128-by-128 table. */
void clear_town_tile_grid(void) {
    s16 row;
    s16 column;

    for (row = 0; row < 128; row++) {
        for (column = 0; column < 128; column++) {
            town_tile_grid[(row * 128) + column] = 0;
        }
    }
}
