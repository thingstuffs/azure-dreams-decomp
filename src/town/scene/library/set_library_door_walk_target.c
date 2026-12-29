#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/object.h"


/* Set the scene position to X 1248, Y 1184. */
void set_library_door_walk_target(void) {
    TownResourceContext *root = town_scene_root;
    root->position->variables[TOWN_VAR_X] = 1248;
    root->position->variables[TOWN_VAR_Y] = 1184;
}
