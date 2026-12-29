#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"
#include "main/data.h"


/* Clears the card hardware status and any pending hardware events (done, error, timeout and new card). */
void card_dev_drain_hardware_events(void) {
    card_dev_hardware_status = CARD_EVENT_NONE;
    TestEvent_8007C9C8(dev_card_hw_done_event);
    TestEvent_8007C9C8(dev_card_hw_error_event);
    TestEvent_8007C9C8(dev_card_hw_timeout_event);
    TestEvent_8007C9C8(dev_card_hw_new_event);
}
