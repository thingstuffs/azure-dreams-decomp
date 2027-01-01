#include "frontend/libcard/boot_card_server_state.h"
#include "common.h"
#include "main.h"

/* Return the hardware status. If nonzero, clear it and test the four hardware events before returning. */
s32 card_boot_take_hardware_status(void) {
    s32 hardware_event;

    hardware_event = CARD_EVENT_NONE;
    if (card_hardware_status[0] != CARD_EVENT_NONE) {
        hardware_event = card_hardware_status[0];
        card_boot_drain_hardware_events();
    }
    return hardware_event;
}
