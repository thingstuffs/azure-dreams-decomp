#include "frontend/libcard/boot_card_server_state.h"
#include "common.h"
#include "main.h"



/* Cancel any current card operation and return 5 for failure, or return 0 if idle. */
s32 card_boot_fail_operation(void) {
    s32 status;

    status = CARD_STATUS_PENDING;
    if (card_operation_state[0] != CARD_OPERATION_NONE) {
        status = CARD_STATUS_FAILED;
        card_operation_state[0] = CARD_OPERATION_NONE;
    }
    return status;
}
