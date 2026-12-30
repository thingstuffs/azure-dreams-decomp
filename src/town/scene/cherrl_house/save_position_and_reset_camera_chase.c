#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/motion.h"

/* Keeps the place where the player stands and lets the camera follow its usual target again. */
void save_position_and_reset_camera_chase(void) {
    cherrl_house_player_position.x.v = town_scene_root->position->variables[TOWN_VAR_X] << 16;
    cherrl_house_player_position.y.v = town_scene_root->position->variables[TOWN_VAR_Y] << 16;
    cherrl_house_player_position.z.v = 0;
    town_scene_root->services->tcame_chase_set(0);
    town_scene_root->services->tcame_chase_fix_reset(NULL);
}
