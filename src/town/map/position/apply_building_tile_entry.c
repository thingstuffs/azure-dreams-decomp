#include "common.h"
#include "town/map.h"
#include "town/map/position.h"
#include "town/map/building_tiles.h"


/* Copy the indexed building tile block into the town grid at (x, y). */
void apply_building_tile_entry(s16 x, s16 y, u8 entry_index) {
    copy_variant_building_tiles(x, y, town_building_tile_variants[entry_index]);
}
