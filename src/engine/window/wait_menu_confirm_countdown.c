#include "common.h"

#include "engine/window.h"
#include "engine/window/choice_info.h"
#include "slus/data.h"

/* Decrements the countdown and resets state before switching handlers when it expires. */
void wait_menu_confirm_countdown(WindowOverlayBody *overlay) {
    overlay->countdown--;
    if (overlay->countdown <= 0) {
        overlay->head.child_state[WINDOW_CHOICE_CURSOR] = WINDOW_PART_REMOVE;
        overlay->head.finished[WINDOW_CHOICE_CURSOR] = 0;
        overlay->handler = &request_message_advance_on_second_flag;
    }
}
