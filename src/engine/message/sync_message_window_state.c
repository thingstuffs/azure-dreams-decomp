#include "engine/message.h"
#include "engine/message/data.h"
#include "slus/utility_hooks.h"


/* Processes global state, updates the inner context, and saves then clears its status byte. */
void sync_message_window_state(MessageWindowLinks *links)
{
    ScriptController *controller = &runtime_script_state;

    return_zero_variadic(message_window_primary_sync_format, controller);
    return_zero_variadic(message_window_tail_sync_format, &controller->window.cursor);
    return_zero_variadic(message_window_detail_sync_format, &controller->window.message_handler);
    sync_message_window_data(links->window);
    links->window->field86 = links->window->active;
    links->window->active = 0;
}
