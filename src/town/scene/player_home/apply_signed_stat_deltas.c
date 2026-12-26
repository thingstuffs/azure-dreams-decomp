#include "shared/town_person_ids.h"
#include "shared/record_ptrs.h"
#include "shared/vector.h"
#include "shared/town_root.h"
#include "town/scene.h"

/* Invoke the callback and add two signed deltas to the current stats. */
void apply_signed_stat_deltas(SignedPair16 *deltas)
{
    TownPositionState *first_stats;
    TownPositionState *second_stats;

    town_scene_root->services->anyone_now_pos_get(TOWN_PERSON_PLAYER);

    first_stats = town_scene_root->position;
    first_stats->x += deltas->x;
    second_stats = town_scene_root->position;
    second_stats->y += deltas->y;
}
