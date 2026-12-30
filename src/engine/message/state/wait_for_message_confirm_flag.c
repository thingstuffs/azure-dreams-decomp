#include "common.h"

#include "engine/message/state.h"
#include "engine/message/callbacks.h"
#include "engine/message.h"

/* Clear the choice and advance request, then wait for confirmation in update_message_confirm_wait. */
void wait_for_message_confirm_flag(MessageWindow *window) {
    window->choice_selection = 0;
    window->advance_requested = 0;
    window->message_handler = &update_message_confirm_wait;
}
