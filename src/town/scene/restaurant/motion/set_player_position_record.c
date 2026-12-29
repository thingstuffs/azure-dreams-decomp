#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/vector.h"
#include "town/scene/motion.h"
#include "town/data.h"

/* Turns the camera to the place where the player stands, on the ground. */
void set_player_position_record(void) {
    town_player_fixed_position.x.v = town_scene_root->position->variables[TOWN_VAR_X] << 16;
    town_player_fixed_position.y.v = town_scene_root->position->variables[TOWN_VAR_Y] << 16;
    town_player_fixed_position.z.v = 0;
    town_scene_root->services->tcame_chase_set(0);
    town_scene_root->services->tcame_chase_fix(&town_player_fixed_position);
}
