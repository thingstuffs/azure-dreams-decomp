#include "common.h"
#include "shared/entity.h"
#include "town/person/position.h"
#include "town/map.h"
#include "town/scene/motion/offset_queries.h"

/* Probe for ground eight units above the position by subtracting 0x80000 from Z. Return the smallest qualifying Z or
 * 0x400 if none qualifies. */
s16 query_ground_height(const ObjectPosition *position) {
    TownPositionQueryScratch probe;
    SVECTOR plane_storage;
    SVECTOR *plane = &plane_storage;

    probe.position.x = position->x.v;
    probe.position.y = position->y.v;
    probe.position.z = position->z.v - WORLD_UNITS(8);
    return find_min_qualifying_plane_height_at(&probe.position, &plane);
}
