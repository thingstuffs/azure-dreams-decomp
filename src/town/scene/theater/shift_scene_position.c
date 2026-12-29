#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/motion.h"

typedef void (*Callback)(s32);


/* Puts the player's position into the script variables, 0x40 more in X and Y. */
void shift_scene_position(void)
{
    town_scene_root->services->player_now_pos_get(1);
    town_scene_root->position->variables[TOWN_VAR_X] += 0x40;
    town_scene_root->position->variables[TOWN_VAR_Y] += 0x40;
}
