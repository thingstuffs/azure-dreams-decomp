#include "modules/main_server_ship.h"
#include "common.h"
#include "main.h"



/* Clears a pending flag and returns 5 if it was set, or 0 otherwise. */
s32 card_boot_fail_operation(void) {
    s32 status;

    status = CARD_STATUS_PENDING;
    if (card_operation_state[0] != CARD_OPERATION_NONE) {
        status = CARD_STATUS_FAILED;
        card_operation_state[0] = CARD_OPERATION_NONE;
    }
    return status;
}
