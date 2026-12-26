#include "modules/main_server_ship.h"
#include "common.h"
#include "main.h"



/* Latches card_hardware_status as 1 and returns zero. */
s32 card_boot_latch_hw_done(void) {
    card_hardware_status[0] = CARD_EVENT_DONE;
    return 0;
}
