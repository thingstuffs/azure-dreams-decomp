/* Squared distance. */
#include "town/scene/common/squared_distance_and_nearest_point.h"
#include "town/player.h"
#include "shared/town_root.h"

/* Compute the squared distance between two 3D points. */
s32 squared_distance_3s(SVECTOR *point_a, SVECTOR *point_b) {
    s32 diff;
    s32 total;

    diff = point_b->vx;
    diff -= point_a->vx;
    total = diff * diff;
    diff = point_b->vy;
    diff -= point_a->vy;
    total += diff * diff;
    diff = point_b->vz;
    diff -= point_a->vz;
    return total + diff * diff;
}

/* Return the first point with the least squared distance to the query. Assert if no distance beats 0x7FFFFFFF. */
SVECTOR *find_nearest_point_3s(SVECTOR *entries, SVECTOR *query_point, s32 entry_count) {
    SVECTOR *best_entry;
    s32 best_distance_sq;
    s32 index;
    s32 distance_sq;
    best_distance_sq = 0x7FFFFFFF;
    best_entry = NULL;
    for (index = 0; index < entry_count; index++) {
        distance_sq = squared_distance_3s(entries, query_point);
        if (distance_sq < best_distance_sq) {
            best_entry = entries;
            best_distance_sq = distance_sq;
        }
        entries += 1;
    }
    if (best_entry == NULL) {
        town_scene_root->services->assert_printf(player_assert_format, player_assert_filename, 0x40);
        town_scene_root->services->assert_exit(1);
    }
    return best_entry;
}
