#include "shared/town_person_ids.h"
#include "shared/record_ptrs.h"
#include "shared/vector.h"
#include "shared/town_root.h"
#include "town/scene.h"

/* Call a scene service for the player, then move the scene's position record by the signed X and Y step. */
void set_position_to_player_plus_deltas(SignedPair16 *deltas) {
    ScriptVariableBlock *position;
    ScriptVariableBlock *same_position;

    town_scene_root->services->anyone_now_pos_get(TOWN_PERSON_PLAYER);

    position = town_scene_root->position;
    position->variables[TOWN_VAR_X] += deltas->x;
    same_position = town_scene_root->position;
    same_position->variables[TOWN_VAR_Y] += deltas->y;
}
