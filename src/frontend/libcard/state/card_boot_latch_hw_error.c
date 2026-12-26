#include "modules/main_server_ship.h"
#include "common.h"
#include "main.h"

/* Set card_hardware_status[0] to 2 and return zero. */
s32 card_boot_latch_hw_error(void) {
    card_hardware_status[0] = CARD_EVENT_ERROR;
    return 0;
}
