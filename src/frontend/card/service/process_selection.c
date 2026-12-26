#include "common.h"
#include "frontend/card/event_callbacks.h"
#include "frontend/card/service.h"
#include "frontend/card/server_imports.h"
#include "frontend/card/service/event_mode_data.h"
#include "frontend/card/service/operation_state_data.h"
#include "frontend/card/service/selected_channel_data.h"
#include "frontend/libcard.h"
#include "frontend/card.h"

/* Processes the selection selection_state and clears the selected slot on completion. */
s32 process_selection(void)
{
    s32 selection_state;
    s32 return_code;
    s32 *selected_slot;

    selection_state = card_ui_operation_state;
    return_code = CARD_STATUS_PENDING;
    if (selection_state != CARD_OPERATION_NONE) {
        switch (selection_state) {
        case CARD_OPERATION_INFO:
            card_dev_drain_sw_events();
            if ((libcard_select_slot(card_selected_channel) != 0) &&
                ((_card_status_80408644(card_selected_channel != 0) & 4) != 0)) {
                card_ui_event_mode = selection_state;
                card_ui_operation_state++;
                break;
            }
            card_ui_operation_state = CARD_OPERATION_NONE;
            return_code = CARD_STATUS_FAILED;
            break;
        case CARD_OPERATION_LOAD:
            selected_slot = dev_card_channel_completion_flags;
            if (card_selected_channel != 0) {
                selected_slot++;
            }
            return_code = CARD_STATUS_UNFORMATTED;
            *selected_slot = 0;
            card_ui_operation_state = CARD_OPERATION_NONE;
            break;
        default:
            return_code = CARD_STATUS_FAILED;
            break;
        }
    }
    return return_code;
}
