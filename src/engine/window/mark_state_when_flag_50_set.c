#include "common.h"

#include "engine/message.h"
#include "engine/window.h"
#include "engine/window/choice_info.h"

/* If the first finished flag is set, marks the linked message window and selects select_menu_initializer_from_message_handler. */
void advance_message_after_window_shrinks(WindowOverlayBody *state) {
    if (state->finished[WINDOW_ADVANCE_CURSOR] != 0) {
        state->message->advance_requested = 1;
        state->handler = &select_menu_initializer_from_message_handler;
    }
}
