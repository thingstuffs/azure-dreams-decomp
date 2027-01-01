#include "common.h"
#include "town/player/coordinates.h"

/* Tests whether the squared distance is below the squared threshold. */
u32 points_within_distance_b(struct SVECTOR *point_a, struct SVECTOR *point_b, s32 threshold) {
    return squared_distance_3s(point_a, point_b) < (u32)(threshold * threshold);
}
