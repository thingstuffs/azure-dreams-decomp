#include "common.h"
#include "engine/message.h"

/* Call wait_message_voice_start when the object's flag is set. */
void advance_message_on_flag(MessageWindow *window) {
    if (window->advance_requested != 0) {
        wait_message_voice_start(window);
    }
}
