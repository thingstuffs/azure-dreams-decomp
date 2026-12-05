#include "modules/main_server_ship.h"
#include "common.h"
#include "main.h"



/* Clears a pending flag and returns 5 if it was set, or 0 otherwise. */
s32 card_boot_fail_operation(void) {
    s32 status;

    status = 0;
    if (card_operation_state[0] != 0) {
        status = 5;
        card_operation_state[0] = 0;
    }
    return status;
}
