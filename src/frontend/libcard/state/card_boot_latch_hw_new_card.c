#include "frontend/libcard/boot_card_server_state.h"
#include "common.h"
#include "main.h"



/* Latches card_hardware_status as 4 and returns zero. */
s32 card_boot_latch_hw_new_card(void) {
    card_hardware_status[0] = CARD_EVENT_NEW;
    return 0;
}
