#include "common.h"

#include "engine/message/state.h"
#include "engine/message/callbacks.h"
#include "engine/message.h"





/* Clear the choice and advance request, then wait for confirmation in advance_message_on_confirm_flag. */
void wait_for_message_confirm_flag(MessageWindow *window) {
    window->choice_selection = 0;
    window->advance_requested = 0;
    window->message_handler = &advance_message_on_confirm_flag;
}
