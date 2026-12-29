#include "common.h"
#include "town/map/position/read_map_cell_at_tile_g01115.h"
#include "town/person.h"
#include "town/map.h"



/* Returns 0x18 for lookup codes in three special ranges, or 0x60 otherwise. */
s32 get_map_cell_height_offset(ObjectPosition *coordinates) {
    s32 lookupCode;

    lookupCode = read_map_cell_at_world_position(coordinates->x.w.i, coordinates->y.w.i) & 0xFFFF;
    if (lookupCode >= 0xC0 && lookupCode <= 0xC2) {
        return 0x18;
    }
    if (lookupCode >= 0xC7 && lookupCode <= 0xC9) {
        return 0x18;
    }
    if (lookupCode >= 0xCE && lookupCode <= 0xD0) {
        return 0x18;
    }
    lookupCode = 0;
    return 0x60;
}

