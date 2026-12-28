#include "common.h"
#include "frontend/card/event_callbacks.h"
#include "frontend/card.h"
#include "frontend/card/service/operation_state_data.h"
#include "main/data.h"

/* card_ui_operation_state is a flag word outside this overlay's own memory, so its address is bound here. */

/* Ends any running card request and returns CARD_STATUS_NO_CARD if one was running, else CARD_STATUS_PENDING. */
s32 card_dev_clear_op_no_card(void) {
    s32 status;

    status = CARD_STATUS_PENDING;
    if (card_ui_operation_state != CARD_OPERATION_NONE) {
        status = CARD_STATUS_NO_CARD;
        card_ui_operation_state = CARD_OPERATION_NONE;
    }
    return status;
}
