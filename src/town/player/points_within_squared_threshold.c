#include "common.h"
#include "town/player/coordinates.h"

/* Whether the two points are nearer to each other than the threshold. */
u32 points_within_distance(struct SVECTOR *point_a, struct SVECTOR *point_b, s32 threshold)
{
    return squared_distance_3s(point_a, point_b) < (u32)(threshold * threshold);
}
