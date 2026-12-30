/* Start a four-tick wait facing zero or half a turn before resuming mode dispatch. */
#include "town/player/state/four_tick_waits_with_fixed_facing.h"
#include "town/player.h"
#include "town/player/object.h"
#include "shared/direction.h"

/* Show the target frames, face angle 0, stop the player and after four updates go back to
 * dispatch_state_callback_by_mode. */
void start_facing_zero_four_tick_player_wait(TownPlayerRecord *player, ObjectPosition *position,
                                             struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(target_action_direction_frames, player, sprite);
    town_action_reset_byte[0] = 0;
    player->sub_callback = &resume_player_dispatch_on_timeout;
    player->facing = 0;
    player->timer = 4;
    clear_object_velocity((position));
}

/* Select the target action's frames, face the player at half a turn, stop them, and wait four ticks. */
void start_half_turn_four_tick_player_wait(TownPlayerRecord *player, ObjectPosition *position,
                                           struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(target_action_direction_frames, player, sprite);
    town_action_reset_byte[0] = 0;
    player->facing = ANGLE_HALF_TURN;
    player->sub_callback = &resume_player_dispatch_on_timeout;
    player->timer = 4;
    clear_object_velocity((position));
}
