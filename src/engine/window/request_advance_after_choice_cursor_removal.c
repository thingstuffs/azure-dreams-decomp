#include "common.h"

#include "engine/message.h"
#include "engine/window.h"
#include "engine/window/choice_info.h"

/* If the second finished flag is set, marks the linked message window and selects select_menu_initializer_from_message_handler. */
void request_advance_after_choice_cursor_removal(WindowOverlayBody *overlay) {
    if (overlay->head.finished[WINDOW_CHOICE_CURSOR] != WINDOW_CHILD_PENDING) {
        overlay->message->advance_requested = 1;
        overlay->handler = &select_menu_initializer_from_message_handler;
    }
}
