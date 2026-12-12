#include "common.h"
#include "town/map/surface_queries.h"
#include "shared/entity.h"
#include "town/scene.h"
#include "town/scene/motion/offset_queries.h"

s16 find_min_qualifying_plane_height_at(); /* Unprototyped: two or three arguments; the third register argument is ignored. */                    /* extern */
extern Vec4i surface_probe_sample_offsets[4];

/* Returns the smaller query result capped at 0x80 and writes its associated output. */
s32 get_min_surface_probe_capped(ObjectPosition *source, struct TownVec **out_detail) {
    TownPositionQueryScratch query;
    struct TownVec *detail;
    s16 candidate;
    s16 minimum;

    query.position.x = source->x.v;
    query.position.y = source->y.v;
    query.position.z = source->z.v - source->velocity_z.v;
    minimum = find_min_qualifying_plane_height_at(&query.position, &detail);
    *out_detail = detail;
    query.position.x = source->x.v;
    query.position.y = source->y.v;
    query.position.z = source->z.v - source->velocity_z.v;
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
