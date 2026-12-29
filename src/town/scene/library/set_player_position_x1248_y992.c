#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/object.h"


/* Set the scene position to X 1248, Y 992. */
void set_player_position_x1248_y992(void) {
    town_scene_root->position->variables[TOWN_VAR_X] = 1248;
    town_scene_root->position->variables[TOWN_VAR_Y] = 992;
}
