/* Recovered retail twin. */
#include "common.h"
#include "town/map/surface_queries.h"
#include "town/map.h"

#include "shared/vector.h"
#include "town/scene/secondary_probe_samples_data.h"

typedef struct {
    SurfaceQueryPosition position;
    s32 pad[3];
} S_8008ECC0_Vec;

/* Queries the lowest surface at an indexed offset and removes its Y offset, preserving sentinel 0x7FFF. */
s16 evaluate_summed_position_minus_y_offset(IntVector3 *position, TownProbeSample *offsets, s32 offset_index)
{
    S_8008ECC0_Vec query_position;
    TownProbeSample *offset;
    s16 result;

    offset_index *= sizeof(TownProbeSample);
    offset = (TownProbeSample *)(offset_index + (unsigned long)offsets);
    query_position.position.x.v = position->x + offset->x;
    query_position.position.y.v = position->y + offset->y;
    query_position.position.z.v = position->z + offset->z;
    result = find_lowest_surface_height_at(&query_position.position);

    if (result == (s16)0x7FFF) {
        return (u16)0x7FFF;
    }
    return result - offset->y / 0x10000;
}
