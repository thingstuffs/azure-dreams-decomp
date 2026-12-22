#include "shared/object_node.h"
#include "common.h"
#include "slus/owned_800448BC.h"
#include "town/map.h"
#include "slus/tile_key_pair_count_data.h"

/* Start an empty list in the body of a newly allocated node. */
void reset_tile_coordinate_records(void) {
    ObjectNodeHeader *record;

    record = allocate_flagged_object_node(0);
    tile_coordinate_records = NODE_BODY(record);
    tile_coordinate_records->tile_x = 0;
    tile_key_pair_count = 0;
}
