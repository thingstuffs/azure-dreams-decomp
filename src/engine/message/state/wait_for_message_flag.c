#include "engine/message/callbacks.h"
#include "engine/message/state.h"
#include "engine/message.h"





/* Clear the object's state byte and set its handler to advance_message_on_flag. */
void wait_for_message_flag(MessageWindow *window) {
    window->advance_requested = 0;
    window->message_handler = &advance_message_on_flag;
}
