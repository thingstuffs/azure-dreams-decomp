#include "common.h"
#include "frontend/card.h"
#include "frontend/card/event_callbacks.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/service.h"
#include "frontend/card/server_imports.h"
#include "frontend/card/service/event_mode_data.h"
#include "frontend/card/service/operation_state_data.h"
#include "frontend/card/service/selected_channel_data.h"

/*
 * Advances the card request: info returns CARD_STATUS_READY for a channel loaded before, else starts a load once a
 * port is ready; a load ends with CARD_STATUS_CHANGED; an unknown request returns CARD_STATUS_FAILED.
 */
s32 poll_selected_card_slot(void) {
    s32 status;
    s32 *slot_flag;
    s32 *completion_flag;
    s32 selected_channel;
    u32 operation;

    operation = card_ui_operation_state;
    status = CARD_STATUS_PENDING;
    if (operation != CARD_OPERATION_NONE) {
        switch (operation) {
        case CARD_OPERATION_INFO:
            slot_flag = &dev_card_channel_completion_flags[0];
            if (card_selected_channel != DEV_CARD_PORT_ONE) {
                slot_flag = &dev_card_channel_completion_flags[1];
            }
            if (*slot_flag != DEV_CARD_LOAD_NEEDED) {
                card_ui_operation_state = CARD_OPERATION_NONE;
                status = CARD_STATUS_READY;
            } else if (((card_server__card_status(0) & 1) != 0) ||
                       ((card_server__card_status(1) & 1) != 0)) {
                card_dev_drain_software_events();
                while (card_server__card_load(card_selected_channel) == 0) {
                }
                card_ui_event_mode = CARD_EVENTS_SOFTWARE;
                card_ui_operation_state = CARD_OPERATION_LOAD;
            }
            return status;
        case CARD_OPERATION_CLEAR:
            break;
        case CARD_OPERATION_LOAD:
            selected_channel = card_selected_channel;
            completion_flag = dev_card_channel_completion_flags;
            if (selected_channel != DEV_CARD_PORT_ONE) {
                completion_flag++;
                status = CARD_STATUS_CHANGED;
            } else {
                status = CARD_STATUS_CHANGED;
            }
            *completion_flag = DEV_CARD_LOAD_DONE;
            card_ui_operation_state = CARD_OPERATION_NONE;
            break;
        default:
            status = CARD_STATUS_FAILED;
            break;
        }
    }
    return status;
}
