#include "common.h"
#include "m2c_compat.h"
#include "dungeon/level.h"



/* Pass the record coordinates to sample_terrain_surface_height. */
s16 get_surface_height_at_record(ObjectPosition *record) {
    return sample_terrain_surface_height((u16)record->x.w.i, (u16)record->y.w.i, record->z.w.i);
}
