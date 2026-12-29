/* Copies nonzero cells from a size-prefixed block into the shared map grid. */
#include "common.h"
#include "town/map.h"
#include "town/map/building_grid_g00638.h"
#include "shared/game_work.h"

/* Returns the current value of town_tile_grid. */
static __inline__ u16 *grid_base(void) { return town_tile_grid; }

/* Copies a width-and-height-prefixed block to the destination grid, skipping zero entries. */
void copy_nonzero_tiles_to_grid(s16 dst_x, s16 dst_y, u16 *src) {
    s16 row;
    s16 col;
    u16 height;
    s16 width;
    u16 entry;

    width = *src++;
    height = *src++;
    row = 0;
    while ((row << 0x10) < (height << 0x10)) {
        col = 0;
        while (col < width) {
            entry = *src;
            if (entry != 0) {
                grid_base()[(((row + dst_y) << TOWN_GRID_SHIFT) + col + dst_x)] = entry;
            }
            col++;
            src++;
        }
        row++;
    }
}
