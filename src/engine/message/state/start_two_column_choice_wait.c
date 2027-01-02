#include "common.h"

#include "engine/message/state.h"
#include "engine/message/callbacks.h"
#include "engine/message.h"

/* Clears two state fields and sets the next handler to update_two_column_choice_wait. */
void start_two_column_choice_wait(MessageWindow *window) {
    window->choice_selection = 0;
    window->advance_requested = 0;
    window->message_handler = &update_two_column_choice_wait;
}
