#include "common.h"

#include "engine/message.h"

#include "slus/data.h"

/* Calls the window's indexed handler, then sets its next handler to update_message_window. */
void run_script_callback_and_resume_message(MessageWindow *window) {
    script_indexed_callbacks[window->service_index]();
    window->message_handler = &update_message_window;
}
