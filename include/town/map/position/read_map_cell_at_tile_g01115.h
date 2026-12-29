#ifndef TOWN_MAP_POSITION_READ_MAP_CELL_AT_TILE_G01115_H
#define TOWN_MAP_POSITION_READ_MAP_CELL_AT_TILE_G01115_H
/* Map lookup and row packing dependencies. */

#include "common.h"
#include "slus/town_map_selection_data.h"
#include "shared/game_work.h"
#include "town/map/range_group_checks_g00652.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "town/map/position.h"


#include "town/map/entry_processor_data.h"

/* town_map_packed_pixels stores one four-bit group per tile in row order. */
enum MapPackedLayout {
    MAP_PACKED_ROW_SHIFT = 6, /* Convert a row index into a byte offset for 128 pixels packed two per byte */
    MAP_PACKED_ROW_WORDS = 0x20, /* Upload each row as 32 VRAM words holding four pixels each */
    MAP_PACKED_ROWS = 0x80, /* Stop the packing task after the last row of the uploaded image */
    MAP_PACKED_WIDTH = 0x80, /* Pack one pixel per tile and wrap nibble positions at the row width */
};

#endif
