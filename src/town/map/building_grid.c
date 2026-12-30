/* Building grid. */
#include "town/map/building_grid.h"
#include "town/map.h"
#include "shared/game_work.h"

/* Writes zero to all 16,384 consecutive halfwords in row-major order. */
void clear_building_grid(u16 *grid) {
    s16 row;
    s16 column;

    for (row = 0; row < TOWN_GRID_SIDE; row++) {
        for (column = 0; column < TOWN_GRID_SIDE; column++) {
            *grid++ = 0;
        }
    }
}

/* Updates the active entries through rebuild_building_regions_and_spawns. */
void update_active_building_entries(void) {
    rebuild_building_regions_and_spawns();
}

/* Clears the 128 by 128 grid and initializes its building scene objects. */
void clear_and_initialize_building_grid(u16 *grid) {
    clear_building_grid(grid);
    place_active_building_and_rebuild_spawns(grid);
}
