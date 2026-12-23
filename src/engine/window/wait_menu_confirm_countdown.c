#include "common.h"

#include "engine/window.h"
#include "engine/window/choice_info.h"
#include "slus/data.h"

/* Decrements the countdown and resets state before switching handlers when it expires. */
void wait_menu_confirm_countdown(WindowOverlayBody *overlay) {
    u16 countdown;

    overlay->countdown--;
    if (overlay->countdown <= 0) {
        overlay->cursor_state[WINDOW_CHOICE_CURSOR] = 0xFF;
        overlay->finished[WINDOW_CHOICE_CURSOR] = 0;
        overlay->handler = &request_message_advance_on_second_flag;
    }
}
