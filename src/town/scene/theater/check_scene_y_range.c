#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene.h"

/* Returns whether Vivian's Y is from 0x401 to 0x4FF. */
s32 check_scene_y_range(void) {
    town_scene_root->services->anyone_now_pos_get(TOWN_PERSON_VIVIAN);
    return town_scene_root->position->variables[TOWN_VAR_Y] >= 0x401 &&
           town_scene_root->position->variables[TOWN_VAR_Y] <= 0x4FF;
}
