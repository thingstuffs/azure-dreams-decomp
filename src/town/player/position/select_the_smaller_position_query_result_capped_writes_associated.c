#include "common.h"
#include "town/player/coordinates.h"
#include "town/map.h"
#include "town/player/position.h"
#include "town/scene/corrected_probe_samples_data.h"
#include "town/scene/motion/offset_queries.h"

/* Selects the smaller position query result, capped at 64, and writes its associated value. */
s16 query_capped_surface_height(ObjectPosition *position, struct SVECTOR **out_value) {
    TownPositionQueryScratch local_pos;
    struct SVECTOR *query_value;
    ObjectPosition *motion;
    struct SVECTOR **query_value_ptr;
    s32 result;
    s16 min_result;
    s16 candidate_result;

    motion = &town_collision_motion;
    query_value_ptr = &query_value;
    local_pos.position.x = position->x.v;
    local_pos.position.y = position->y.v;
    local_pos.position.z = position->z.v - motion->velocity_z.v;
    min_result = find_min_qualifying_plane_height_at(&local_pos.position, query_value_ptr);
    *out_value = query_value;
    local_pos.position.x = position->x.v;
    local_pos.position.y = position->y.v;
    local_pos.position.z = position->z.v - motion->velocity_z.v;
    candidate_result = find_smallest_corrected_probe_z(&local_pos.position, town_corrected_probe_samples, 4, query_value_ptr, min_result,
                                                     *out_value);
    if (candidate_result < min_result) {
        min_result = candidate_result;
        *out_value = query_value;
    }
    if (min_result >= 64) {
        min_result = 64;
    }
    result = min_result;
    return result;
}

/* min_result is copied into result before it is returned, to match the original. */
