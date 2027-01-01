#include "common.h"
#include "engine/message/data.h"
#include "slus/data.h"

#include "engine/message.h"
#include "slus.h"
#include "slus/utility_hooks.h"

/* Sync text speed. For a pending script, finish scrolling, reset the return stack and switch scripts. Then run the
 * window handler. */
void sync_and_run_message_window(MessageWindow *window) {
    ScriptController *window_controller;
    s8 text_speed;

    return_zero_variadic(message_window_sync_trace_format);
    return_zero_variadic(message_window_audio_sync_format, read_sound_mode_blocking_status(SOUND_KIND_STREAM));
    return_zero_variadic(message_window_sync_trace_format);

    window_controller = window->controller;
    text_speed = window_controller->text_speed;

    if (window_controller->text_speed != window_controller->previous_text_speed) {
        window_controller->previous_text_speed = text_speed;
        window->text_speed = text_speed;
    }

    if (window->controller->pending_script != NULL) {
        u8 *pending_script;

        if (window->message_handler == scroll_message_rows) {
            do {
                scroll_message_rows(window);
            } while (window->message_handler != update_message_window);
        }

        pending_script = window->controller->pending_script;
        window->text_advance_mode = MESSAGE_TEXT_PACED;
        window->message_handler = update_message_window;
        window->returns.next = window->returns.addresses;
        window->cursor = pending_script;
        window->controller->pending_script = NULL;
    }

    if (window->message_handler == NULL) {
        window->message_handler = update_message_window;
    }
    window->message_handler(window);
}
