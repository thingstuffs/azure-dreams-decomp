#include "common.h"
#include "town/scene/script_hooks.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene.h"

/* Set scene X and Y to 0x4E0. */
void set_library_exit_target(void) {
    town_scene_root->position->variables[TOWN_VAR_X] = 0x4E0;
    town_scene_root->position->variables[TOWN_VAR_Y] = 0x4E0;
}
