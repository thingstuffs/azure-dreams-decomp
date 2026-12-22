#include "common.h"
#include "frontend/card/event_callbacks.h"
#include "frontend/card.h"
#include "frontend/card/service/operation_state_data.h"
#include "main/data.h"

/* card_ui_operation_state is a flag word outside this overlay's own memory, so its address is bound here. */

/* Clears the pending flag and returns 4 if it was set, or 0 otherwise. */
s32 card_dev_clear_op_busy(void) {
    s32 status;

    status = 0;
    if (card_ui_operation_state != 0) {
        status = 4;
        card_ui_operation_state = 0;
    }
    return status;
}
