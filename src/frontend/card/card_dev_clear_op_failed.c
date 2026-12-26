#include "common.h"
#include "frontend/card/event_callbacks.h"
#include "frontend/card.h"
#include "frontend/card/service/operation_state_data.h"
#include "main/data.h"

/* card_ui_operation_state is a flag word outside this overlay's own memory, so its address is bound here. */

/* Clears the flag and returns 5 if it was set, or 0 otherwise. */
s32 card_dev_clear_op_failed(void) {
    s32 result;

    result = CARD_STATUS_PENDING;
    if (card_ui_operation_state != CARD_OPERATION_NONE) {
        result = CARD_STATUS_FAILED;
        card_ui_operation_state = CARD_OPERATION_NONE;
    }
    return result;
}
