#include "frontend/libcard/boot_card_server_state.h"
#include "common.h"
#include "sdk/libapi.h"
#include "main.h"




/* Requests information on a card, retrying until the request is accepted, then records CARD_OPERATION_INFO with
 * software events. Returns 1. */
s32 card_boot_request_info(s32 card_channel) {
    card_boot_drain_software_events();
    do {

    } while (_card_info(card_channel) == 0);
    card_event_backend_mode[0] = CARD_EVENTS_SOFTWARE;
    card_operation_state[0] = CARD_OPERATION_INFO;
    return 1;
}
