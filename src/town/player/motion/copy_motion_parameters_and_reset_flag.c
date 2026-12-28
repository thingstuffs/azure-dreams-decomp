#include "common.h"
#include "town/player/motion.h"
#include "town/player/record.h"
#include "town/player.h"

#include "town/player/action_reset_data.h"


/* Leave the player to invoke_object_state_callback: save the position as movement target and the facing in
 * saved_facing, and clear town_action_reset_byte. */
void copy_motion_parameters_and_reset_flag(TownPlayerRecord *player, ObjectPosition *position) {
    u16 saved_value;
    u16 source_value;

    player->action_callback = invoke_object_state_callback;
    player->move_target_x = position->x.w.i;
    saved_value = player->facing;
    source_value = position->y.w.i;
    player->saved_facing = saved_value;
    player->move_target_y = source_value;
    town_action_reset_byte[0] = 0;
}
