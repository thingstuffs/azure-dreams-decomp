#include "shared/record_ptrs.h"
#include "shared/vector.h"
#include "shared/town_root.h"
#include "town/scene.h"

/* Invoke the callback and add two signed deltas to the current stats. */
void apply_signed_stat_deltas(SignedPair16 *deltas)
{
    TownPositionState *first_stats;
    TownPositionState *second_stats;

    town_scene_root->services->callback_258(1);

    first_stats = town_scene_root->position;
    first_stats->x += deltas->x;
    second_stats = town_scene_root->position;
    second_stats->y += deltas->y;
}
