#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/server_imports.h"
#include "frontend/card/service/operation_state_data.h"
#include "frontend/card/service/event_mode_data.h"

/* Request information on a card, retrying until the request is accepted, then record CARD_OPERATION_INFO with
 * software events. Always returns 1. */
s32 card_dev_start_info_request(s32 channel) {
    card_dev_drain_software_events();
    do {

    } while (card_server__card_info(channel) == 0);
    card_ui_event_mode = CARD_EVENTS_SOFTWARE;
    card_ui_operation_state = CARD_OPERATION_INFO;
    return 1;
}
