#include "common.h"
#include "engine/message/data.h"
#include "slus/data.h"

#include "engine/message.h"
#include "slus.h"

extern s32 return_zero_variadic(void *, ...);

/* Synchronize changed data, consume the pending value, and run the state callback. */
void sync_message_window_data(MessageWindow *window)
{
    ScriptController *controller_2;
    u8 value_byte;

    return_zero_variadic(message_window_sync_trace_format);
    return_zero_variadic(message_window_audio_sync_data, read_sound_mode_blocking_status(4));
    return_zero_variadic(message_window_sync_trace_format);

    controller_2 = window->controller;
    value_byte = controller_2->text_speed;

    if (controller_2->text_speed != controller_2->previous_text_speed) {
        controller_2->previous_text_speed = value_byte;
        window->text_speed = value_byte;
    }

    if (window->controller->pending_script != 0) {
        u8 *pending_script;

        if (window->message_handler == scroll_message_rows) {
            do {
                scroll_message_rows(window);
            } while (window->message_handler != update_message_window);
        }

        pending_script = window->controller->pending_script;
        window->text_advance_mode = 0;
        window->message_handler = update_message_window;
        window->returns.next = window->returns.addresses;
        window->cursor = pending_script;
        window->controller->pending_script = 0;
    }

    if (window->message_handler == 0) {
        window->message_handler = update_message_window;
    }
    window->message_handler(window);
}
