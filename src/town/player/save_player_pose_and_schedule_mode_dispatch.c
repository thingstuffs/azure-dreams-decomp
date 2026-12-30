#include "town/player/save_player_pose_and_schedule_mode_dispatch.h"
#include "town/player/stand_player_and_schedule_mode_dispatch.h"
#include "common.h"
#include "town/player.h"
#include "town/player/motion.h"
#include "shared/sprite_frame_state.h"

/* Save the player's X, Y and facing, stop in standing pose and schedule dispatch by mode. Set start_player_standing
 * as the deferred action. */
void save_player_pose_and_schedule_mode_dispatch(TownPlayerRecord *player, ObjectPosition *position,
                                                 SpriteFrameState *sprite) {
    copy_motion_parameters_and_reset_flag(player, position);
    stand_player_and_schedule_mode_dispatch(player, position, sprite);
    town_player_action_callback = start_player_standing;
}
