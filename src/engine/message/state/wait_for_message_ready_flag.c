#include "common.h"

#include "engine/message/state.h"
#include "engine/message/callbacks.h"
#include "engine/message.h"





/* Clears two state fields and sets the next handler to advance_message_on_ready_flag. */
void wait_for_message_ready_flag(MessageWindow *window) {
    window->choice_selection = 0;
    window->advance_requested = 0;
    window->message_handler = &advance_message_on_ready_flag;
}
