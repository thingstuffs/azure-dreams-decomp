#include "frontend/libcard/boot_card_server_state.h"
#include "common.h"
#include "main.h"

/* Processes state 2, returning 5 on reset or advancing to state 3. */
s32 card_boot_start_load_after_clear(void) {
    s32 status;

    status = CARD_STATUS_PENDING;
    if (card_operation_state[0] == CARD_OPERATION_CLEAR) {
        card_boot_drain_software_events();
        if (_card_load(card_selected_channel_alias[0]) == 0) {
            card_operation_state[0] = CARD_OPERATION_NONE;
            status = CARD_STATUS_FAILED;
        } else {
            card_event_backend_mode[0] = CARD_EVENTS_SOFTWARE;
            card_operation_state[0]++;
        }
    }
    return status;
}
