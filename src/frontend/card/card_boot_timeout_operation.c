#include "frontend/libcard/boot_card_server_state.h"
#include "common.h"
#include "main.h"



/* Clear any active card operation and return 4 if one was active, otherwise 0. */
s32 card_boot_timeout_operation(void) {
    s32 status;

    status = CARD_STATUS_PENDING;
    if (card_operation_state[0] != CARD_OPERATION_NONE) {
        status = CARD_STATUS_NO_CARD;
        card_operation_state[0] = CARD_OPERATION_NONE;
    }
    return status;
}
