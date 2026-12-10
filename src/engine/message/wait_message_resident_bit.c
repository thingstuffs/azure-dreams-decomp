#include "common.h"

#include "engine/message.h"
#include "engine/object.h"

/* Sets the object's handler when its status check succeeds. */
void wait_message_resident_bit(MessageWindow *window) {
    if (test_resident_bitmap_bit(window->wait_flag) != 0) {
        window->message_handler = &update_message_window;
    }
}
