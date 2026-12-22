#include "common.h"
#include "town/map/surface_queries.h"
#include "shared/entity.h"
#include "town/scene.h"
#include "town/scene/motion/offset_queries.h"
#include "town/scene/motion/probe_sample_storage.h"

#include "town/map.h"

/* Returns the smaller query result capped at 0x80 and writes its associated output. */
s32 get_min_surface_probe_capped(ObjectPosition *motion, struct TownVec **out_detail) {
    TownPositionQueryScratch query;
    struct TownVec *detail;
    s16 candidate;
    s16 minimum;

    query.position.x = motion->x.v;
    query.position.y = motion->y.v;
    query.position.z = motion->z.v - motion->velocity_z.v;
    minimum = find_min_qualifying_plane_height_at(&query.position, &detail);
    *out_detail = detail;
    query.position.x = motion->x.v;
    query.position.y = motion->y.v;
    query.position.z = motion->z.v - motion->velocity_z.v;
    candidate = select_lowest_corrected_probe(&query.position, surface_probe_sample_offsets, 4, &detail, (s32) minimum, *out_detail);
    if (candidate < minimum) {
        minimum = candidate;
        *out_detail = detail;
    }
    if (minimum >= 0x80) {
        minimum = 0x80;
    }
    return minimum;
}
