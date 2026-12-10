#include "common.h"
#include "frontend/card/event_callbacks.h"
#include "frontend/card.h"
#include "frontend/card/service/operation_state_data.h"
#include "main/data.h"

/* card_ui_operation_state is a dynamic/overlay-local flag word far outside this overlay's own
 * vram window and is not present in config/generated/slus_006.14.undefined_syms.txt,
 * so the generic ld -T script cannot resolve it; bind it explicitly at its real
 * linked address (narrow absolute symbol form). */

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
