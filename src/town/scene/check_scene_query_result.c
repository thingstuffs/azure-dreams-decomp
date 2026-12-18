#include "common.h"
#include "town/scene/grid_entry_query.h"
#include "town.h"


/* Return whether find_entry_index_by_grid_bytes returns a value other than -1. */
s32 check_scene_query_result(s32 grid_y, s32 grid_x) {
    return ~find_entry_index_by_grid_bytes(grid_y, grid_x) != 0;
}
