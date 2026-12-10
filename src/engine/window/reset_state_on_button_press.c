#include "common.h"
#include "shared/game_work.h"
#include "m2c_compat.h"

#include "engine/window.h"
#include "engine/window/choice_info.h"

/* Resets state fields and selects the next handler when either trigger bit is set. */
void reset_state_on_button_press(WindowOverlayBody *state) {
    if ((g_game_work.pressed_buttons) & 0x60) {
        state->state = 0xFF;
        state->finished[0] = 0;
        state->handler = &advance_message_after_window_shrinks;
    }
}
