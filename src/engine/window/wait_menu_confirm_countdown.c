#include "common.h"

#include "engine/window.h"
#include "engine/window/choice_info.h"
#include "slus/data.h"

/* When the confirmation countdown expires, request cursor removal and wait for it to finish before advancing the
 * message. */
void wait_menu_confirm_countdown(WindowOverlayBody *overlay) {
    overlay->countdown--;
    if (overlay->countdown <= 0) {
        overlay->head.child_state[WINDOW_CHOICE_CURSOR] = WINDOW_PART_REMOVE;
        overlay->head.finished[WINDOW_CHOICE_CURSOR] = WINDOW_CHILD_PENDING;
        overlay->handler = &request_advance_after_choice_cursor_removal;
    }
}
