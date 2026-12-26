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
 * Polls the selected card slot, starts and waits for a detected card event, and sets the channel
 * completion flag on state-three completion. Resets operation state and returns status one for an
 * already marked slot, two for completion, or five for an unknown state.
 */
s32 poll_selected_card_slot(void) {
    s32 status;
    s32 *slot_flag;
    s32 *completion_flag;
    s32 selected_slot;
    u32 state;

    state = card_ui_operation_state;
    status = CARD_STATUS_PENDING;
    if (state != CARD_OPERATION_NONE) {
        switch (state) {
        case CARD_OPERATION_INFO:
            slot_flag = &dev_card_channel_completion_flags[0];
            if (card_selected_channel != 0) {
                slot_flag = &dev_card_channel_completion_flags[1];
            }
            if (*slot_flag != 0) {
                card_ui_operation_state = CARD_OPERATION_NONE;
                status = CARD_STATUS_READY;
            } else if (((_card_status_80408644(0) & 1) != 0) ||
                       ((_card_status_80408644(1) & 1) != 0)) {
                card_dev_drain_hw_events();
                while (_card_load_80408674(card_selected_channel) == 0) {
                }
                card_ui_event_mode = CARD_EVENTS_SOFTWARE;
                card_ui_operation_state = CARD_OPERATION_LOAD;
            }
            return status;
        case CARD_OPERATION_CLEAR:
            break;
        case CARD_OPERATION_LOAD:
            selected_slot = card_selected_channel;
            completion_flag = dev_card_channel_completion_flags;
            if (selected_slot != 0) {
                completion_flag++;
                status = CARD_STATUS_CHANGED;
            } else {
                status = CARD_STATUS_CHANGED;
            }
            *completion_flag = 1;
            card_ui_operation_state = CARD_OPERATION_NONE;
            break;
        default:
            status = CARD_STATUS_FAILED;
            break;
        }
    }
    return status;
}
