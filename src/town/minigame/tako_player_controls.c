/* The waiting player's input (a step up or down, or a timed action) and the return to standing. */
#include "town/minigame/tako_player_controls.h"
#include "town/player.h"
#include "shared/sprite_frame_state.h"
#include "town/event.h"
#include "shared/pad_state.h"
#include "town/player_callbacks_api.h"

/* Waiting player's input: Cross starts a timed action; Up or Down moves the player a step, at most one step each way
 * from the start. */
void handle_player_up_down_and_cross_input(TownPlayerRecord *entity, ObjectPosition *position,
                                           SpriteFrameState *sprite) {
    GameWork *game_work = &g_game_work;
    s32 adjustment;

    if (game_work->controller.pressed & PAD_CROSS) {
        entity->timer = 4;
        dispatch_selected_entry_if_nonzero(timed_action_direction_frames, entity, sprite);
        entity->sub_callback = update_timed_player_action;
    } else if ((game_work->controller.pressed & PAD_UP) && ((adjustment = town_player_target_adjustment) >= 0)) {
        town_player_target_adjustment = adjustment - 1;
        entity->facing = ANGLE_HALF_TURN;
        entity->timer = 4;
        dispatch_selected_entry_if_nonzero(slow_to_stop_direction_frames, entity, sprite);
        entity->sub_callback = update_player_move_to_target;
    } else if ((game_work->controller.pressed & PAD_DOWN) && ((adjustment = town_player_target_adjustment) <= 0)) {
        town_player_target_adjustment = adjustment + 1;
        entity->facing = 0;
        entity->timer = 4;
        dispatch_selected_entry_if_nonzero(slow_to_stop_direction_frames, entity, sprite);
        entity->sub_callback = update_player_move_to_target;
    }
}

/* Counts down, then restores the standing frames and forward_player_state_update; checks the player's input on every
 * call. */
void return_player_to_standing_on_timeout(TownPlayerRecord *player, ObjectPosition *position,
                                          SpriteFrameState *sprite) {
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
