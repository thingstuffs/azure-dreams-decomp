#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/object.h"


/* Set scene X to 1248 and Y to 1184, then return Y. */
s32 set_mia_library_door_target(void) {
    town_scene_root->position->variables[TOWN_VAR_X] = 1248;
    return (town_scene_root->position->variables[TOWN_VAR_Y] = 1184);
}
