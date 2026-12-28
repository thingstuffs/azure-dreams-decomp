/* Advance and update the player state. */
#include "town/player/state_update_g00548.h"
#include "town/player.h"
#include "shared/sprite_frame_state.h"
#include "town/event.h"
#include "shared/pad_state.h"
#include "town/player_callbacks_api.h"

/* Waiting player's input: Cross starts a timed action; Up or Down moves the player a step, at most one step each way
 * from the start. */
void handle_player_up_down_and_cross_input(TownPlayerRecord *entity, ObjectPosition *position, SpriteFrameState *sprite) {
    GameWork *state = &g_game_work;
    s32 adjustment;

    if (state->pressed_buttons & PAD_CROSS) {
        entity->timer = 4;
        dispatch_selected_entry_if_nonzero(timed_action_direction_frames, entity, sprite);
        entity->sub_callback = advance_timed_action_handler;
    } else if ((state->pressed_buttons & PAD_UP) && ((adjustment = town_player_target_adjustment) >= 0)) {
        town_player_target_adjustment = adjustment - 1;
        entity->facing = ANGLE_HALF_TURN;
        entity->timer = 4;
        dispatch_selected_entry_if_nonzero(slow_to_stop_direction_frames, entity, sprite);
        entity->sub_callback = advance_player_toward_target;
    } else if ((state->pressed_buttons & PAD_DOWN) && ((adjustment = town_player_target_adjustment) <= 0)) {
        town_player_target_adjustment = adjustment + 1;
        entity->facing = 0;
        entity->timer = 4;
        dispatch_selected_entry_if_nonzero(slow_to_stop_direction_frames, entity, sprite);
        entity->sub_callback = advance_player_toward_target;
    }
}

/* Decrement the countdown, switch the state's table on expiry, and update the state. */
void return_player_to_standing_on_timeout(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    player->timer--;
    if (player->timer <= 0) {
        dispatch_selected_entry_if_nonzero(standing_direction_frames, player, sprite);
        player->sub_callback = forward_player_state_update;
    }
    handle_player_up_down_and_cross_input(player, position, sprite);
}

/* Forward the object and values to handle_player_up_down_and_cross_input. */
void forward_player_state_update(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    handle_player_up_down_and_cross_input(player, position, sprite);
}
