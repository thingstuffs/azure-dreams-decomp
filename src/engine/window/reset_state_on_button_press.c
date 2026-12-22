#include "common.h"
#include "shared/game_work.h"

#include "engine/window.h"
#include "engine/window/choice_info.h"
#include "shared/pad_state.h"

/* Resets state fields and selects the next handler when either trigger bit is set. */
void reset_state_on_button_press(WindowOverlayBody *state) {
    if ((g_game_work.pressed_buttons) & (PAD_CIRCLE | PAD_CROSS)) {
        state->cursor_state[WINDOW_ADVANCE_CURSOR] = 0xFF;
        state->finished[WINDOW_ADVANCE_CURSOR] = 0;
        state->handler = &advance_message_after_window_shrinks;
    }
}
