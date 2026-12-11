#include "common.h"

#include "engine/message.h"

extern void (*script_indexed_callbacks[])(void);

/* Calls the window's indexed handler, then sets its next handler to update_message_window. */
void run_indexed_handler_and_set_next(MessageWindow *window) {
    script_indexed_callbacks[window->service_index]();
    window->message_handler = &update_message_window;
}
