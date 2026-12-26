#include "modules/main_server_ship.h"
#include "common.h"
#include "main.h"






/* Returns which of the software events of a card has come, enum CardEvent. */
s32 card_boot_poll_software_events(void)
{
    s32 matching_slot = CARD_EVENT_NONE;

    if (func_8006A024(card_sw_done_event[0]) != 0) {
        matching_slot = CARD_EVENT_DONE;
    } else {
        if (func_8006A024(card_sw_error_event[0]) != 0) {
            matching_slot = CARD_EVENT_ERROR;
        } else {
            if (func_8006A024(card_sw_timeout_event[0]) != 0) {
                matching_slot = CARD_EVENT_TIMEOUT;
            } else {
                if (func_8006A024(card_sw_new_event[0]) != 0) {
                    matching_slot = CARD_EVENT_NEW;
                }
            }
        }
    }
    return matching_slot;
}
