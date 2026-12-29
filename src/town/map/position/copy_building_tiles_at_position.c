#include "common.h"
#include "town/map.h"
#include "town/map/position.h"

/* Pass the coordinates and source block unchanged to the variant tile copier. */
void copy_building_tiles_at_position(s16 x, s16 y, u16 *src_tiles) {
    copy_variant_building_tiles(x, y, src_tiles);
}
