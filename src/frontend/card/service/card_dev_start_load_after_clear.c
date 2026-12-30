#include "common.h"
#include "frontend/card/event_callbacks.h"
#include "frontend/card.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/server_imports.h"
#include "frontend/card/service/event_mode_data.h"
#include "frontend/card/service/operation_state_data.h"
#include "main/data.h"

/* Card clear step: start loading the selected card; if the load is refused, end the request with CARD_STATUS_FAILED,
 * else move on and return CARD_STATUS_PENDING. */
s32 card_dev_start_load_after_clear(void) {
    s32 result;

    result = CARD_STATUS_PENDING;

    if (card_ui_operation_state == CARD_OPERATION_CLEAR) {
        card_dev_drain_software_events();
        if (card_server__card_load(card_selected_channel) == 0) {
            card_ui_operation_state = CARD_OPERATION_NONE;
            result = CARD_STATUS_FAILED;
        } else {
            card_ui_event_mode = CARD_EVENTS_SOFTWARE;
            card_ui_operation_state++;
        }
    }
    return result;
}
