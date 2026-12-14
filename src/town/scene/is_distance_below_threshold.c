typedef signed int s32;
typedef unsigned int u32;

#include "town/player/coordinates.h"

/* Tests whether the squared distance is below the squared threshold. */
u32 is_distance_below_threshold(struct SVECTOR *point_a, struct SVECTOR *point_b, s32 threshold)
{
    s32 threshold_copy;

    /* MATCH: Keep separate sign paths for the same squared limit to preserve register saves. */
    if (threshold < 0) {
        threshold_copy = threshold;
        return squared_distance_3s(point_a, point_b) < (u32)threshold_copy * threshold_copy;
    } else {
        threshold_copy = threshold;
        return squared_distance_3s(point_a, point_b) < (u32)threshold_copy * threshold_copy;
    }
}
