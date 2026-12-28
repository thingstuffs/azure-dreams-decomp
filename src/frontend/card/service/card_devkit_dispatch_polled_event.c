#include "common.h"
#include "frontend/card/event_callbacks.h"
#include "frontend/card/service.h"
#include "frontend/card/service/event_mode_data.h"
#include "frontend/card/server_aliases.h"

typedef card_dev_event_callback_fn Callback;
typedef card_dev_event_table CallbackTable;

typedef struct CallbackTables {
    CallbackTable software;
    Callback pad;
    CallbackTable hardware;
} CallbackTables;

/* Polls the event set of the running card request and, when an event arrived, runs its callback and returns the
 * result; else returns 0. */
s32 card_devkit_dispatch_polled_event(void)
{
    CallbackTables callbacks;
    CallbackTables *tables;
    Callback callback;
    s32 state;
    s32 result;

    callbacks.software = card_devkit_software_event_callbacks;
    callbacks.hardware = card_devkit_hardware_event_callbacks;
    result = 0;
    state = card_ui_event_mode;
    tables = &callbacks;
    if (state == CARD_EVENTS_SOFTWARE) {
        result = card_devkit_poll_first_software_event();
        if (result != 0) {
            callback = tables->software.slot[result];
            result = callback();
        }
    } else if (state == CARD_EVENTS_HARDWARE) {
        result = card_devkit_poll_hardware_status_8040153C();
        if (result != 0) {
            callback = tables->hardware.slot[result];
            result = callback();
        }
    }
    return result;
}
