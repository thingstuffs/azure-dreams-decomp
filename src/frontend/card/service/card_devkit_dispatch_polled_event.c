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
s32 card_devkit_dispatch_polled_event(void) {
    CallbackTables callbacks;
    CallbackTables *tables;
    Callback callback;
    s32 mode;
    s32 result;

    callbacks.software = card_devkit_software_event_callbacks;
    callbacks.hardware = card_devkit_hardware_event_callbacks;
    result = CARD_STATUS_PENDING;
    mode = card_ui_event_mode;
    tables = &callbacks;
    if (mode == CARD_EVENTS_SOFTWARE) {
        result = card_devkit_poll_first_software_event();
        if (result != CARD_EVENT_NONE) {
            callback = tables->software.handlers[result];
            result = callback();
        }
    } else if (mode == CARD_EVENTS_HARDWARE) {
        result = card_server_card_boot_take_hardware_status();
        if (result != CARD_EVENT_NONE) {
            callback = tables->hardware.handlers[result];
            result = callback();
        }
    }
    return result;
}
