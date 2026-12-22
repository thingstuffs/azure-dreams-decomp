#include "common.h"
#include "shared/game_work.h"
#include "engine/message.h"
#include "engine/window.h"
#include "engine/window/choice_info.h"
#include "shared/pad_state.h"


/* Decrement the countdown, restoring the callback on expiry or updating the selection from state flags. */
void update_menu_choice_timed(WindowOverlayBody *object) {
    u16 ticks_left;
    GameWork *state;

    state = &g_game_work;
    ticks_left = object->countdown - 1;
    object->countdown = ticks_left;
    if ((s16)ticks_left <= 0) {
        object->cursor_state[WINDOW_CHOICE_CURSOR] = 0xff;
        object->finished[WINDOW_CHOICE_CURSOR] = 0;
        object->message->choice_selection = object->message->choice_count;
        object->handler = request_message_advance_on_second_flag;
    } else {
        if ((((u32)state->pressed_buttons)) & PAD_CIRCLE) {
            object->cursor_state[WINDOW_CHOICE_CURSOR] = object->message->choice_count - 1;
            confirm_timed_menu_choice(object);
        } else if ((((u32)state->pressed_buttons)) & PAD_CROSS) {
            object->cursor_state[WINDOW_CHOICE_CURSOR] = 0;
            confirm_timed_menu_choice(object);
        }
    }
}
