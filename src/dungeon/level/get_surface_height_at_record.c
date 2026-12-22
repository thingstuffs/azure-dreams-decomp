#include "common.h"
#include "dungeon/level.h"



/* Pass the record coordinates to sample_terrain_surface_height. */
s16 get_surface_height_at_record(ObjectPosition *position) {
    return sample_terrain_surface_height(position->x.w.i, position->y.w.i, position->z.w.i);
}
