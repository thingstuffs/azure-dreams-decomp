#include "common.h"
#include "shared/game_work.h"
#include "engine/message.h"
#include "engine/window.h"
#include "engine/window/choice_info.h"
#include "shared/pad_state.h"


/* Decrement the countdown, restoring the callback on expiry or updating the selection from state flags. */
void update_menu_choice_timed(WindowOverlayBody *overlay) {
    GameWork *state;

    state = &g_game_work;
    overlay->countdown--;
    if ((s16)overlay->countdown <= 0) {
        overlay->cursor_state[WINDOW_CHOICE_CURSOR] = 0xff;
        overlay->finished[WINDOW_CHOICE_CURSOR] = 0;
        overlay->message->choice_selection = overlay->message->choice_count;
        overlay->handler = request_message_advance_on_second_flag;
    } else {
        if ((((u32)state->pressed_buttons)) & PAD_CIRCLE) {
            overlay->cursor_state[WINDOW_CHOICE_CURSOR] = overlay->message->choice_count - 1;
            confirm_timed_menu_choice(overlay);
        } else if ((((u32)state->pressed_buttons)) & PAD_CROSS) {
            overlay->cursor_state[WINDOW_CHOICE_CURSOR] = 0;
            confirm_timed_menu_choice(overlay);
        }
    }
}
