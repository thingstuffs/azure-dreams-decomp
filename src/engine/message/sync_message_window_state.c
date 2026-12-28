#include "engine/message.h"
#include "engine/message/data.h"
#include "slus/utility_hooks.h"


/* Syncs the message window's data, then saves its active flag and clears it. */
void sync_message_window_state(MessageWindowLinks *links)
{
    ScriptController *controller = &runtime_script_state;

    return_zero_variadic(message_window_primary_sync_format, controller);
    return_zero_variadic(message_window_tail_sync_format, &controller->window.cursor);
    return_zero_variadic(message_window_detail_sync_format, &controller->window.message_handler);
    sync_and_run_message_window(links->window);
    links->window->previous_active = links->window->active;
    links->window->active = 0;
}
