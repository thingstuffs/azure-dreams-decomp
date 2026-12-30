#include "common.h"
#include "frontend/card/service.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"


/* Returns which of the software events of a card has come, enum CardEvent. */
s32 card_devkit_poll_first_software_event(void) {
    s32 result;

    result = CARD_EVENT_NONE;
    if (card_server_TestEvent(dev_card_sw_done_event) != 0) {
        result = CARD_EVENT_DONE;
    } else {
        if (card_server_TestEvent(dev_card_sw_error_event) != 0) {
            result = CARD_EVENT_ERROR;
        } else {
            if (card_server_TestEvent(dev_card_sw_timeout_event) != 0) {
                result = CARD_EVENT_TIMEOUT;
            } else {
                if (card_server_TestEvent(dev_card_sw_new_event) != 0) {
                    result = CARD_EVENT_NEW;
                }
            }
        }
    }
    return result;
}
