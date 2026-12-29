#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/motion.h"

typedef void (*Callback)(s32);


/* Puts the player's facing and position into the script variables, the position 0x20 more in X and 0x10 less in
 * Y. */
void store_shifted_player_position_and_facing(void)
{
    town_scene_root->services->player_now_pos_get(1);
    town_scene_root->services->player_now_ang_get(1);
    town_scene_root->position->x += 0x20;
    town_scene_root->position->y -= 0x10;
}
