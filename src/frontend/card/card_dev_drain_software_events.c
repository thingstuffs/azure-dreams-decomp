#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"
#include "main/data.h"

/* Clears any pending card software events (done, error, timeout and new card) by testing each one. */
void card_dev_drain_software_events(void) {
    card_server_TestEvent(dev_card_sw_done_event);
    card_server_TestEvent(dev_card_sw_error_event);
    card_server_TestEvent(dev_card_sw_timeout_event);
    card_server_TestEvent(dev_card_sw_new_event);
}
