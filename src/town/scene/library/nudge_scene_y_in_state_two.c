#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/motion.h"

/* Get Mia's position, then the player's position and angle (script services anyone_now_pos_get, player_now_pos_get
 * and player_now_ang_get). If script variable 0 is 2, put Y 0x30 beyond Mia's on the player's side and return 1; else
 * return 0. */
s32 nudge_scene_y_in_state_two(void) {
    ScriptVariableBlock *position;
    s32 saved_y;

    town_scene_root->services->anyone_now_pos_get(TOWN_PERSON_MIA);
    saved_y = town_scene_root->position->variables[TOWN_VAR_Y];
    town_scene_root->services->player_now_pos_get(1);
    town_scene_root->services->player_now_ang_get(1);

    position = town_scene_root->position;
    if (position->variables[0] == 2) {
        if (position->variables[TOWN_VAR_Y] > saved_y) {
            position->variables[TOWN_VAR_Y] = saved_y + 0x30;
        } else {
            position->variables[TOWN_VAR_Y] = saved_y - 0x30;
        }
        return 1;
    }
    return 0;
}
