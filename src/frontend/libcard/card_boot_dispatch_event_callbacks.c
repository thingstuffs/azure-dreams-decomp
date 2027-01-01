#include "frontend/libcard/boot_card_server_state.h"
#include "common.h"
#include "main.h"

/* Polls the card events of the current mode and, if one came, returns its handler's result, else 0. */
s32 card_boot_dispatch_event_callbacks(void) {
    CallbackWork callback_sets;
    card_event_callback_fn *software_callbacks;
    s32 mode;
    s32 result;

    callback_sets.software = card_software_handlers;
    callback_sets.hardware = card_hardware_handlers;
    result = CARD_STATUS_PENDING;
    mode = card_event_backend_mode[0];
    software_callbacks = callback_sets.software.handlers;
    if (mode == CARD_EVENTS_SOFTWARE) {
        result = card_boot_poll_software_events();
        if (result != CARD_EVENT_NONE) {
            result = software_callbacks[result]();
        }
    } else if (mode == CARD_EVENTS_HARDWARE) {
        result = card_boot_take_hardware_status();
        if (result != CARD_EVENT_NONE) {
            result = callback_sets.hardware.handlers[result]();
        }
    }
    return result;
}
