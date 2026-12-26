#include "common.h"
#include "frontend/card/event_callbacks.h"
#include "frontend/card.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/server_imports.h"
#include "frontend/card/service/event_mode_data.h"
#include "frontend/card/service/operation_state_data.h"
#include "main/data.h"

/* Boot step 2: run the loader and either request retry code 5 or bump the attempt counter. */
s32 card_dev_advance_boot_step(void) {
    s32 result;

    result = CARD_STATUS_PENDING;

    if (card_ui_operation_state == CARD_OPERATION_CLEAR) {
        card_dev_drain_hw_events();
        if (_card_load_80408674(card_selected_channel) == 0) {
            card_ui_operation_state = CARD_OPERATION_NONE;
            result = CARD_STATUS_FAILED;
        } else {
            card_ui_event_mode = CARD_EVENTS_SOFTWARE;
            card_ui_operation_state++;
        }
    }
    return result;
}
