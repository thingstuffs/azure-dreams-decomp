#include "common.h"
#include "shared/game_work.h"

#include "engine/window.h"
#include "engine/window/choice_info.h"
#include "shared/pad_state.h"

/* On Circle or Cross removes the message's advance cursor and waits for it to close. */
void dismiss_advance_cursor_on_button_press(WindowOverlayBody *overlay) {
    if (g_game_work.controller.pressed & (PAD_CIRCLE | PAD_CROSS)) {
        overlay->head.child_state[WINDOW_ADVANCE_CURSOR] = WINDOW_PART_REMOVE;
        overlay->head.finished[WINDOW_ADVANCE_CURSOR] = WINDOW_CHILD_PENDING;
        overlay->handler = &update_advance_cursor_removal;
    }
}
