#include "engine/message.h"

typedef s32 (*Func8003875CHandler)(u32);

#include "slus/data.h"

/* Calls the selected handler and schedules the follow-up callback on a nonzero result. */
void run_message_table_handler(MessageWindow *window) {
    s32 result;

    result = script_group_callback_tables[window->service_index][window->service_entry](window->last_service_result);
    if (result != 0) {
        window->last_service_result = result;
        window->message_handler = update_message_window;
    }
}
