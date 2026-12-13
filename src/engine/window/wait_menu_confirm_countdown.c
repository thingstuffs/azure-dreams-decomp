#include "common.h"

#include "engine/window.h"
#include "engine/window/choice_info.h"
#include "slus/data.h"

/* Decrements the countdown and resets state before switching handlers when it expires. */
void wait_menu_confirm_countdown(WindowOverlayBody *state) {
    u16 countdown;

    countdown = state->countdown - 1;
    state->countdown = countdown;
    if ((countdown << 0x10) <= 0) {
        state->cursor_state[WINDOW_CHOICE_CURSOR] = 0xFF;
        state->finished[WINDOW_CHOICE_CURSOR] = 0;
        state->handler = &request_message_advance_on_second_flag;
    }
}
