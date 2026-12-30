#include "frontend/libcard/boot_card_server_state.h"
#include "common.h"
#include "main.h"



/* Clears card_operation_state and drains the software event queue. */
void card_boot_reset_operation_and_drain_events(void) {
    card_operation_state[0] = CARD_OPERATION_NONE;
    card_boot_drain_software_events();
}
