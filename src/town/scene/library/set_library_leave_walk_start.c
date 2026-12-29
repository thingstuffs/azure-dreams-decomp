#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/object.h"


/* Set the scene position to X 1696, Y 864. */
void set_library_leave_walk_start(void) {
    town_scene_root->position->variables[TOWN_VAR_X] = 1696;
    town_scene_root->position->variables[TOWN_VAR_Y] = 864;
}
