#include "common.h"
#include "m2c_compat.h"
#include "engine/message.h"




void wait_message_voice_busy(MessageWindow *window);                            /* extern */

/* Call wait_message_voice_busy when the object's flag is set. */
void advance_message_on_flag(MessageWindow *window) {
    if (window->advance_requested != 0) {
        wait_message_voice_busy(window);
    }
}
