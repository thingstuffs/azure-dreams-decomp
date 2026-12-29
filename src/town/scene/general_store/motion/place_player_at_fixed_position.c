#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/fixed_position.h"
#include "town/scene/motion.h"

void set_ghosh_shop_exit_target(void) {
    town_scene_root->position->variables[TOWN_VAR_X] = 864;
    town_scene_root->position->variables[TOWN_VAR_Y] = 1056;
}
