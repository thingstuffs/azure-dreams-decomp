#include "modules/main_server_ship.h"
#include "common.h"
#include "main.h"

/* Set card_hardware_status[0] to 3 and return zero. */
s32 card_boot_latch_hw_timeout(void) {
    card_hardware_status[0] = 3;
    return 0;
}
