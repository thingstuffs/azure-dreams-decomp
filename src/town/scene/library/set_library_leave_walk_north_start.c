#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"


/* Set the scene position to X 1696, Y 800. */
void set_library_leave_walk_north_start(void) {
    town_scene_root->position->variables[TOWN_VAR_X] = 1696;
    town_scene_root->position->variables[TOWN_VAR_Y] = 800;
}
