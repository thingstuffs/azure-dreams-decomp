#include "common.h"

#include "engine/message.h"

extern u8 script_indexed_callbacks[];

/* Calls the window's indexed handler, then sets its next handler to update_message_window. */
void run_indexed_handler_and_set_next(MessageWindow *window) {
    ((s32 (*)())(*(s32 *)((u8 *)(&script_indexed_callbacks) + ((window->service_index) * 4))))();
    window->message_handler = &update_message_window;
}
