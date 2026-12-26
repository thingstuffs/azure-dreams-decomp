#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/motion.h"




/* Store two 16.16 values, clear the third component, and invoke both callbacks. */
void submit_player_position_record(void) {
    s32 *fixed_values;
    s32 second_value;

    cherrl_house_player_position[0] =
        town_scene_root->position->x
    << 16;
    second_value =
        town_scene_root->position->y;
    fixed_values = cherrl_house_player_position;
    fixed_values[2] = 0;
    fixed_values[1] = second_value << 16;
    town_scene_root->services->tcame_chase_set(0);
    town_scene_root->services->tcame_chase_fix_reset(0);
}
