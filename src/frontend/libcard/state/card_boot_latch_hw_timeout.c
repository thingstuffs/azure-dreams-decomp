#include "frontend/libcard/boot_card_server_state.h"
#include "common.h"
#include "main.h"

/* Set card_hardware_status[0] to 3 and return zero. */
s32 card_boot_latch_hw_timeout(void) {
    card_hardware_status[0] = CARD_EVENT_TIMEOUT;
    return 0;
}
