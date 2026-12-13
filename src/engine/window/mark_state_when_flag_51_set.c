#include "common.h"

#include "engine/message.h"
#include "engine/window.h"
#include "engine/window/choice_info.h"

/* If the second finished flag is set, marks the linked message window and selects select_menu_initializer_from_message_handler. */
void request_message_advance_on_second_flag(WindowOverlayBody *state) {
    if (state->finished[WINDOW_CHOICE_CURSOR] != 0) {
        state->message->advance_requested = 1;
        state->handler = &select_menu_initializer_from_message_handler;
    }
}
