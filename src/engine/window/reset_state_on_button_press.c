#include "common.h"
#include "shared/game_work.h"

#include "engine/window.h"
#include "engine/window/choice_info.h"
#include "shared/pad_state.h"

/* Resets state fields and selects the next handler when either trigger bit is set. */
void dismiss_advance_cursor_on_button_press(WindowOverlayBody *overlay) {
    if (g_game_work.pressed_buttons & (PAD_CIRCLE | PAD_CROSS)) {
        overlay->head.child_state[WINDOW_ADVANCE_CURSOR] = WINDOW_PART_REMOVE;
        overlay->head.finished[WINDOW_ADVANCE_CURSOR] = 0;
        overlay->handler = &advance_message_after_cursor_removal;
    }
}
