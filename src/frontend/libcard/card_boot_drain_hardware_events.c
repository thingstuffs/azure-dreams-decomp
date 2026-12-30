#include "frontend/libcard/boot_card_server_state.h"
#include "common.h"
#include "main.h"
#include "sdk/libapi.h"

/* Clear the event status and test the four event handles. */
void card_boot_drain_hardware_events(void) {
    card_hardware_status[0] = CARD_EVENT_NONE;
    TestEvent(card_hw_done_event[0]);
    TestEvent(card_hw_error_event[0]);
    TestEvent(card_hw_timeout_event[0]);
    TestEvent(card_hw_new_event[0]);
}
