#include "shared/town_person_ids.h"
#include "shared/record_ptrs.h"
#include "shared/vector.h"
#include "shared/town_root.h"
#include "town/scene.h"

/* Call a scene service for the player, then move the scene's position record by the signed X and Y step. */
void get_player_xy_plus_deltas(SignedPair16 *deltas)
{
    TownPositionState *first_stats;
    TownPositionState *second_stats;

    town_scene_root->services->anyone_now_pos_get(TOWN_PERSON_PLAYER);

    first_stats = town_scene_root->position;
    first_stats->x += deltas->x;
    second_stats = town_scene_root->position;
    second_stats->y += deltas->y;
}
