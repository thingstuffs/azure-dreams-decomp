#include "common.h"
#include "shared/vector.h"
#include "town/person/position.h"

#include "town/map.h"

typedef struct {
    IntVector3 coordinates;
    s32 reserved[3];
} HeightProbe;

/* Queries the position after lowering its third coordinate by eight fixed-point units. */
s16 query_lowered_transform_position(void *position) {
    const IntVector3 *coordinates = position;
    HeightProbe adjusted_position;
    TownMapVector result_storage;
    TownMapVector *result_ptr;

    adjusted_position.coordinates.x = coordinates->x;
    adjusted_position.coordinates.y = coordinates->y;
    result_ptr = &result_storage;
    adjusted_position.coordinates.z = coordinates->z + (-0x80000);
    return find_min_qualifying_plane_height_at(&adjusted_position.coordinates, &result_ptr);
}

/* result_ptr is set after x and y are copied and before z, to match the original. */
