#include "common.h"
#include "frontend/card/event_callbacks.h"
#include "frontend/card/service.h"
#include "frontend/card/server_imports.h"
#include "frontend/card/service/event_mode_data.h"
#include "frontend/card/service/operation_state_data.h"
#include "frontend/card/service/selected_channel_data.h"
#include "frontend/card.h"

/* Advances the selected operation of the card screen by one step. INFO starts to clear the new-card mark or reports
 * a failure; LOAD clears the completion flag of the selected channel and reports an unformatted card. */
s32 card_dev_advance_selected_operation(void) {
    s32 operation;
    s32 status;
    s32 *completion_flag;

    operation = card_ui_operation_state;
    status = CARD_STATUS_PENDING;
    if (operation != CARD_OPERATION_NONE) {
        switch (operation) {
        case CARD_OPERATION_INFO:
            card_dev_drain_hardware_events();
            if ((card_server__card_clear(card_selected_channel) != 0) &&
                ((card_server__card_status(card_selected_channel != DEV_CARD_PORT_ONE) & 4) != 0)) {
                card_ui_event_mode = operation;
                card_ui_operation_state++;
                break;
            }
            card_ui_operation_state = CARD_OPERATION_NONE;
            status = CARD_STATUS_FAILED;
            break;
        case CARD_OPERATION_LOAD:
            completion_flag = dev_card_channel_completion_flags;
            if (card_selected_channel != DEV_CARD_PORT_ONE) {
                completion_flag++;
            }
            status = CARD_STATUS_UNFORMATTED;
            *completion_flag = DEV_CARD_LOAD_NEEDED;
            card_ui_operation_state = CARD_OPERATION_NONE;
            break;
        default:
            status = CARD_STATUS_FAILED;
            break;
        }
    }
    return status;
}
