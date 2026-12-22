#include "common.h"
#include "town.h"

/* town_map_mod_read_p: convert world coordinates to tiles and return the map cell there. */
s16 *town_map_mod_read_p(s16 world_x, s16 world_y) {
    s32 tile_x;
    s32 tile_y;

    tile_x = (s16)world_x / 64;
    tile_y = (s16)world_y;
    return map_cell_address_at_tile(tile_x, (tile_y / 64));
}
