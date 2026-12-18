#include "modules/main_server_ship.h"
#include "common.h"
#include "main.h"
#include "sdk/libapi.h"

/* Tests the four card event handles. */
void card_boot_drain_software_events(void) {
    TestEvent(card_sw_done_event[0]);
    TestEvent(card_sw_error_event[0]);
    TestEvent(card_sw_timeout_event[0]);
    TestEvent(card_sw_new_event[0]);
}
