#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"
#include "main/data.h"

/* Clears any pending card software events (done, error, timeout and new card) by testing each one. */
void card_dev_drain_software_events(void) {
    TestEvent_8007C9C8(dev_card_sw_done_event);
    TestEvent_8007C9C8(dev_card_sw_error_event);
    TestEvent_8007C9C8(dev_card_sw_timeout_event);
    TestEvent_8007C9C8(dev_card_sw_new_event);
}
