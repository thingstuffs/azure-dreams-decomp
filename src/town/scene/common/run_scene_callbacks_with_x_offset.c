#include "shared/town_person_ids.h"
#include "common.h"
#include "town/scene/script_hooks.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene.h"

/* Puts Nico's position and the player's facing into the script variables, the position 0x30 more in Y at facing 0 or
 * 2, else 0x40 less in X. */
void set_scene_xy_beside_nico_by_player_angle(void)
{
    TownPositionState *position;
    s32 position_x;

    town_scene_root->services->anyone_now_pos_get(TOWN_PERSON_NICO);
    town_scene_root->services->player_now_ang_get(1);

    position = town_scene_root->position;
    position_x = position->script_var_0;
    if (position_x == 2 || position_x == 0) {
        position->y += 0x30;
        return;
    }
    position->x -= 0x40;
}
