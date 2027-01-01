#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"

/* Ask for Vivian's facing and position. Add 64 to the script Y coordinate for directions 0 and 2, or subtract 64 from X otherwise. */
void adjust_scene_position_after_slot_queries(void) {
    ScriptVariableBlock *position;
    s32 direction;

    town_scene_root->services->anyone_now_ang_get(TOWN_PERSON_VIVIAN);
    town_scene_root->services->anyone_now_pos_get(TOWN_PERSON_VIVIAN);
    position = town_scene_root->position;
    direction = position->variables[0];
    if (direction == 2 || direction == 0) {
        position->variables[TOWN_VAR_Y] += 0x40;
    } else {
        position->variables[TOWN_VAR_X] -= 0x40;
    }
}
