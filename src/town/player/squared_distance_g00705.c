/* Squared distance.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_80330320.
 */
#include "town/player/squared_distance_g00705.h"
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

/* Returns the lowest-valued entry and reports a player.c assertion if none is selected. */
SVECTOR *find_nearest_point_3s(SVECTOR *entries, SVECTOR *eval_context, s32 entry_count) {
    SVECTOR *best_entry;
    s32 best_value;
    s32 index;
    s32 value;
    best_value = 0x7FFFFFFF;
    best_entry = 0;
    for (index = 0; index < entry_count; index++) {
        value = squared_distance_3s(entries, eval_context);
        if (value < best_value) {
            best_entry = entries;
            best_value = value;
        }
        entries += 1;
    }
    if (best_entry == 0) {
        town_scene_root->services->callback_168(D_80016130, D_80016158, 0x40);
        town_scene_root->services->callback_174(1);
    }
    return best_entry;
}
