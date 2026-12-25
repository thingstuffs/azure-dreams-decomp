/* Advance and update the player state. */
#include "town/player/state_update_g00548.h"
#include "town/player.h"
#include "shared/sprite_frame_state.h"
#include "town/event.h"
#include "shared/pad_state.h"
#include "town/player_callbacks_api.h"

/* Update the entity state and handler from global flags and the signed counter. */
void update_player_global_state(TownPlayerRecord *entity, ObjectPosition *position, SpriteFrameState *sprite) {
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
void advance_player_state_table(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    player->timer--;
    if (player->timer <= 0) {
        dispatch_selected_entry_if_nonzero(standing_direction_frames, player, sprite);
        player->sub_callback = forward_player_state_update;
    }
    update_player_global_state(player, position, sprite);
}

/* Forward the object and values to update_player_global_state. */
void forward_player_state_update(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    update_player_global_state(player, position, sprite);
}
