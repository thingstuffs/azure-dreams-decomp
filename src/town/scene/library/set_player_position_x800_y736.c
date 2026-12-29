#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/object.h"


/* Set the scene position to X 800, Y 736. */
void set_player_position_x800_y736(void) {
    town_scene_root->position->variables[TOWN_VAR_X] = 800;
    town_scene_root->position->variables[TOWN_VAR_Y] = 736;
}
