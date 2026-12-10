#include "engine/message/callbacks.h"
#include "slus.h"
#include "engine/message.h"



/* Call SD_Call and update the object's handler when its flag is set. */
void advance_message_on_confirm_flag(MessageWindow *window) {
    if (window->advance_requested != 0) {
        SD_Call(0xB4);
        window->message_handler = &update_message_window;
    }
}
