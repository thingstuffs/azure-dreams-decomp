#include "shared/town_person_ids.h"
#include "common.h"
#include "town/scene/script_hooks.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene.h"

/* Run both scene callbacks before reading the position.
 * Increase y for script values zero and two. Otherwise decrease x.
 */
void run_scene_callbacks_with_x_offset(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3)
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
