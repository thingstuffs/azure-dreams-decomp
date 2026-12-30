#include "frontend/libcard/boot_card_server_state.h"
#include "common.h"
#include "main.h"






/* Returns which of the software events of a card has come, enum CardEvent. */
s32 card_boot_poll_software_events(void)
{
    s32 event = CARD_EVENT_NONE;

    if (TestEvent(card_sw_done_event[0]) != 0) {
        event = CARD_EVENT_DONE;
    } else {
        if (TestEvent(card_sw_error_event[0]) != 0) {
            event = CARD_EVENT_ERROR;
        } else {
            if (TestEvent(card_sw_timeout_event[0]) != 0) {
                event = CARD_EVENT_TIMEOUT;
            } else {
                if (TestEvent(card_sw_new_event[0]) != 0) {
                    event = CARD_EVENT_NEW;
                }
            }
        }
    }
    return event;
}
